#ifndef IMAGEPROCESSOR_H
#define IMAGEPROCESSOR_H
#include <QApplication>

#include <QWidget>
#include <QImage>
#include <QKeyEvent>
#include <QPainter>
#include <QFileDialog>
#include <string>

class ImageProcessor : public QWidget
{
    Q_OBJECT

public:
    explicit ImageProcessor(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    // Изображения
    QImage image;
    QImage originalImage;

    // Параметры фильтров (регулируются ДО применения)
    int    medianSize;
    int    gaussianSize;
    double gaussianSigma;
    double laplacianStrength;
    double unsharpAmount;

    // Размеры окна
    static const int MAX_WINDOW_WIDTH;
    static const int MAX_WINDOW_HEIGHT;

    // Интерфейс
    void drawHelp(QPainter &p);
    QRect imageRect() const;

    // Алгоритмы (ТВОИ, БЕЗ ИЗМЕНЕНИЙ)
    void addNoise(const std::string &noiseType);
    void applyMedianFilter(int size);
    void applyGaussianFilter(int size, double sigma);
    void applySharpenLaplacian();
    void applyUnsharpMask();
    void applyEdgeDetection();
    void resetToOriginal();
};

#endif

