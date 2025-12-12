#include "imageprocessor.h"
#include <cmath>
#include <algorithm>
#include <random>

using namespace std;

const int ImageProcessor::MAX_WINDOW_WIDTH  = 1200;
const int ImageProcessor::MAX_WINDOW_HEIGHT = 800;

// =======================
// КОНСТРУКТОР
// =======================
ImageProcessor::ImageProcessor(QWidget *parent)
    : QWidget(parent)
{
    medianSize        = 3;
    gaussianSize      = 3;
    gaussianSigma     = 1.0;
    laplacianStrength = 3.0;
    unsharpAmount     = 1.5;

    QString file = QFileDialog::getOpenFileName(
        this, "Открыть изображение", "",
        "Images (*.png *.jpg *.bmp *.jpeg)"
        );

    if (!file.isEmpty()) {
        originalImage = QImage(file);
        image = originalImage;
    }

    resize(MAX_WINDOW_WIDTH, MAX_WINDOW_HEIGHT);
    setWindowTitle("Фильтрация изображений");
}

// =======================
// ОТРИСОВКА
// =======================
void ImageProcessor::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), Qt::darkGray);

    drawHelp(p);

    if (image.isNull()) return;

    QRect target = imageRect();

    // Масштабирование БЕЗ искажения пропорций
    QImage scaled = image.scaled(
        target.size(),
        Qt::KeepAspectRatio,
        Qt::SmoothTransformation
        );

    QPoint pos = target.center() -
                 QPoint(scaled.width()/2, scaled.height()/2);

    p.drawImage(pos, scaled);
}

// Левая панель с подсказками
void ImageProcessor::drawHelp(QPainter &p)
{
    QRect left(0, 0, 340, height());
    p.fillRect(left, QColor(30,30,30));
    p.setPen(Qt::white);

    QString text =
        "УПРАВЛЕНИЕ\n\n"
        "1 — шум (точки)\n"
        "2 — шум (линии)\n"
        "3 — шум (окружности)\n\n"

        "4 — медианный фильтр\n"
        "Q / W — размер окна\n\n"

        "5 — гауссов фильтр\n"
        "E / R — размер ядра\n"
        "T / Y — sigma\n\n"

        "6 — резкость (Лаплас)\n"
        "U / I — сила\n\n"

        "7 — резкость (Unsharp)\n"
        "O / P — сила\n\n"

        "8 — оконтуривание\n\n"

        "Z — сброс\n"
        "Esc — выход\n\n"

        "----------------------\n"
        "ТЕКУЩИЕ ПАРАМЕТРЫ\n\n"

        "Медианный фильтр:\n"
        "  окно = %1\n\n"

        "Гауссов фильтр:\n"
        "  ядро = %2\n"
        "  sigma = %3\n\n"

        "Резкость (Лаплас):\n"
        "  сила = %4\n\n"

        "Резкость (Unsharp):\n"
        "  сила = %5\n";

    text = text
               .arg(medianSize)
               .arg(gaussianSize)
               .arg(gaussianSigma, 0, 'f', 2)
               .arg(laplacianStrength, 0, 'f', 2)
               .arg(unsharpAmount, 0, 'f', 2);

    p.drawText(
        left.adjusted(10,10,-10,-10),
        Qt::AlignLeft | Qt::AlignTop,
        text
        );
}

// Правая область изображения
QRect ImageProcessor::imageRect() const
{
    return QRect(350, 10,
                 width() - 360,
                 height() - 20);
}

// =======================
// КЛАВИАТУРА
// =======================
void ImageProcessor::keyPressEvent(QKeyEvent *e)
{
    switch (e->key())
    {
    // --- ШУМ ---
    case Qt::Key_1: addNoise("points");  break;
    case Qt::Key_2: addNoise("lines");   break;
    case Qt::Key_3: addNoise("circles"); break;

    // --- МЕДИАННЫЙ ---
    case Qt::Key_Q: medianSize = max(3, medianSize-2); break;
    case Qt::Key_W: medianSize += 2; break;
    case Qt::Key_4: applyMedianFilter(medianSize); break;

    // --- ГАУСС ---
    case Qt::Key_E: gaussianSize = max(3, gaussianSize-2); break;
    case Qt::Key_R: gaussianSize += 2; break;
    case Qt::Key_T: gaussianSigma = max(0.3, gaussianSigma-0.2); break;
    case Qt::Key_Y: gaussianSigma += 0.2; break;
    case Qt::Key_5: applyGaussianFilter(gaussianSize, gaussianSigma); break;

    // --- РЕЗКОСТЬ ---
    case Qt::Key_U: laplacianStrength = max(0.5, laplacianStrength-0.5); break;
    case Qt::Key_I: laplacianStrength += 0.5; break;
    case Qt::Key_6: applySharpenLaplacian(); break;

    case Qt::Key_O: unsharpAmount = max(0.5, unsharpAmount-0.5); break;
    case Qt::Key_P: unsharpAmount += 0.5; break;
    case Qt::Key_7: applyUnsharpMask(); break;

    // --- КОНТУРЫ ---
    case Qt::Key_8: applyEdgeDetection(); break;

    // --- СБРОС ---
    case Qt::Key_Z: resetToOriginal(); break;
    case Qt::Key_Escape: close(); break;
    }

    update();
}

// =======================
// === АЛГОРИТМЫ (ТВОИ) ===
// =======================

void ImageProcessor::addNoise(const std::string& noiseType)
{
    QImage noisy = originalImage;
    int W = noisy.width();
    int H = noisy.height();

    random_device rd;
    mt19937 gen(rd());
    normal_distribution<> dist(0, 25);

    if (noiseType == "points")
    {
        for (int i = 0; i < 500; i++) {
            int x = rand()%W, y = rand()%H;
            int n = dist(gen);
            noisy.setPixel(x,y,qRgb(255+n,255+n,255+n));
        }
    }
    else if (noiseType == "lines")
    {
        for (int k=0;k<3;k++) {
            int y = rand()%H;
            for (int x=0;x<W;x++) {
                int n = dist(gen);
                noisy.setPixel(x,y,qRgb(255+n,255+n,255+n));
            }
        }
    }
    else if (noiseType == "circles")
    {
        int cx=W/2, cy=H/2;
        int R=min(W,H)/2;
        for (int r=5;r<R;r+=10)
            for (int a=0;a<360;a+=2) {
                double rad=a*M_PI/180;
                int x=cx+r*cos(rad), y=cy+r*sin(rad);
                if (x>=0&&y>=0&&x<W&&y<H) {
                    int n=dist(gen);
                    noisy.setPixel(x,y,qRgb(255+n,255+n,255+n));
                }
            }
    }

    image = noisy;
}

void ImageProcessor::applyMedianFilter(int size)
{
    QImage res = image;
    int h=size/2;

    for (int y=h;y<image.height()-h;y++)
        for (int x=h;x<image.width()-h;x++) {
            vector<int> R,G,B;
            for (int ky=-h;ky<=h;ky++)
                for (int kx=-h;kx<=h;kx++) {
                    QColor c(image.pixel(x+kx,y+ky));
                    R.push_back(c.red());
                    G.push_back(c.green());
                    B.push_back(c.blue());
                }
            sort(R.begin(),R.end());
            sort(G.begin(),G.end());
            sort(B.begin(),B.end());
            res.setPixel(x,y,qRgb(R[size],G[size],B[size]));
        }

    image = res;
}

void ImageProcessor::applyGaussianFilter(int size, double sigma)
{
    int h=size/2;
    vector<vector<double>> k(size,vector<double>(size));
    double sum=0;

    for (int y=-h;y<=h;y++)
        for (int x=-h;x<=h;x++) {
            double w=exp(-(x*x+y*y)/(2*sigma*sigma));
            k[y+h][x+h]=w; sum+=w;
        }

    for (auto&r:k) for(double&v:r) v/=sum;

    QImage res=image;

    for (int y=h;y<image.height()-h;y++)
        for (int x=h;x<image.width()-h;x++) {
            double R=0,G=0,B=0;
            for (int ky=-h;ky<=h;ky++)
                for (int kx=-h;kx<=h;kx++) {
                    QColor c(image.pixel(x+kx,y+ky));
                    double w=k[ky+h][kx+h];
                    R+=c.red()*w;
                    G+=c.green()*w;
                    B+=c.blue()*w;
                }
            res.setPixel(x,y,qRgb(
                                   qBound(0,(int)R,255),
                                   qBound(0,(int)G,255),
                                   qBound(0,(int)B,255)));
        }

    image=res;
}

void ImageProcessor::applySharpenLaplacian()
{
    QImage src=image, dst=image;
    double s=laplacianStrength;

    for (int y=1;y<src.height()-1;y++)
        for (int x=1;x<src.width()-1;x++) {
            double R=0,G=0,B=0;
            for (int ky=-1;ky<=1;ky++)
                for (int kx=-1;kx<=1;kx++) {
                    double w=0;
                    if (ky==0&&kx==0) w=4+s;
                    else if (abs(ky)+abs(kx)==1) w=-1;
                    QColor c(src.pixel(x+kx,y+ky));
                    R+=c.red()*w;
                    G+=c.green()*w;
                    B+=c.blue()*w;
                }
            dst.setPixel(x,y,qRgb(
                                   qBound(0,(int)(R/s),255),
                                   qBound(0,(int)(G/s),255),
                                   qBound(0,(int)(B/s),255)));
        }
    image=dst;
}

void ImageProcessor::applyUnsharpMask()
{
    QImage blur=image, src=image;
    int h=2;
    double sigma=gaussianSigma;

    vector<vector<double>> k(5,vector<double>(5));
    double sum=0;

    for(int y=-h;y<=h;y++)
        for(int x=-h;x<=h;x++){
            double w=exp(-(x*x+y*y)/(2*sigma*sigma));
            k[y+h][x+h]=w; sum+=w;
        }

    for(auto&r:k) for(double&v:r) v/=sum;

    for(int y=h;y<src.height()-h;y++)
        for(int x=h;x<src.width()-h;x++){
            double R=0,G=0,B=0;
            for(int ky=-h;ky<=h;ky++)
                for(int kx=-h;kx<=h;kx++){
                    QColor c(src.pixel(x+kx,y+ky));
                    double w=k[ky+h][kx+h];
                    R+=c.red()*w;
                    G+=c.green()*w;
                    B+=c.blue()*w;
                }
            blur.setPixel(x,y,qRgb(
                                    qBound(0,(int)R,255),
                                    qBound(0,(int)G,255),
                                    qBound(0,(int)B,255)));
        }

    QImage res=image;
    double kf=unsharpAmount;

    for(int y=0;y<src.height();y++)
        for(int x=0;x<src.width();x++){
            QColor o(src.pixel(x,y)), b(blur.pixel(x,y));
            res.setPixel(x,y,qRgb(
                                   qBound(0,o.red()+(int)(kf*(o.red()-b.red())),255),
                                   qBound(0,o.green()+(int)(kf*(o.green()-b.green())),255),
                                   qBound(0,o.blue()+(int)(kf*(o.blue()-b.blue())),255)));
        }

    image=res;
}

void ImageProcessor::applyEdgeDetection()
{
    int k[3][3]={{-1,-1,-1},{-1,8,-1},{-1,-1,-1}};
    QImage res=image;

    for(int y=1;y<image.height()-1;y++)
        for(int x=1;x<image.width()-1;x++){
            int R=0,G=0,B=0;
            for(int ky=-1;ky<=1;ky++)
                for(int kx=-1;kx<=1;kx++){
                    QColor c(image.pixel(x+kx,y+ky));
                    int w=k[ky+1][kx+1];
                    R+=c.red()*w;
                    G+=c.green()*w;
                    B+=c.blue()*w;
                }
            res.setPixel(x,y,qRgb(
                                   qBound(0,R,255),
                                   qBound(0,G,255),
                                   qBound(0,B,255)));
        }

    image=res;
}

void ImageProcessor::resetToOriginal()
{
    image = originalImage;
}

