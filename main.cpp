#include <QApplication>
#include <QImage>
#include <QPixmap>
#include <QKeyEvent>
#include <QPainter>
#include <QWidget>
#include <QFileDialog>
#include <cmath>
#include <vector>
#include <algorithm>
#include <random>

#include "imageprocessor.h"  // Подключаем заголовочный файл для ImageProcessor

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    ImageProcessor window;  // Создаем объект для обработки изображений
    window.show();  // Показываем окно

    return app.exec();  // Запуск приложения
}
