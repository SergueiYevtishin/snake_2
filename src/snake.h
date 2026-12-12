#ifndef SNAKE_H
#define SNAKE_H

#include <QWidget>
#include <QPixmap>
#include <QTimerEvent>
#include <QKeyEvent>
#include <QPaintEvent>
#include <cmath>

// Аффинная матрица 3x3 в однородных координатах:
// | a11 a12 a13 |
// | a21 a22 a23 |
// |  0   0   1  |
class Matrix3 {
public:
    Matrix3();
    static Matrix3 identity();
    static Matrix3 translation(double dx, double dy);
    static Matrix3 rotation(double angleRad);

    Matrix3 operator*(const Matrix3 &other) const;
    void apply(double &x, double &y) const;

private:
    double m[3][3];
};

class Snake : public QWidget {
    Q_OBJECT

public:
    Snake(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *) override;
    void timerEvent(QTimerEvent *) override;
    void keyPressEvent(QKeyEvent *) override;

private:
    void loadImages();
    void initGame();
    void blink();
    void locateApple();
    void move();
    void checkCollision();
    void checkApple();
    void updateMoveMatrix();
    void setSpeed(int delay);

    static const int B_WIDTH   = 600;
    static const int B_HEIGHT  = 600;
    static const int DOT_SIZE  = 10;
    static const int ALL_DOTS  = 3600;
    static const int RAND_POS  = 29;
    static const int APPLE_SIZE = 15;
    static const int DELAY     = 140;
    static constexpr double ANGLE_STEP = M_PI / 18.0; // 10 градусов

    int    timerId = 0;     // таймер движения змейки
    int    stepDelay = DELAY;
    int    blinkTimerId = 0;     // таймер мигания
    bool   appleVisible = true;  // рисовать яблоко в этом кадре?
    bool   inGame = false;

    double x[ALL_DOTS];      // координаты сегментов — теперь дробные
    double y[ALL_DOTS];
    int    dots = 3;
    double angle = 0.0;      // текущий курс змейки, радианы

    Matrix3 moveMatrix;      // матрица перемещения головы
    double  apple_x = 0.0;
    double  apple_y = 0.0;

    QPixmap dot;
    QPixmap head;
    QPixmap apple;
};

#endif