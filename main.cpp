#include <QApplication>
#include "src/snake.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    Snake window;
    window.show();
    return app.exec();
}