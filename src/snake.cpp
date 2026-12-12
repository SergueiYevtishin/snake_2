#include "snake.h"
#include <QPainter>
#include <QKeyEvent>
#include <QRandomGenerator>
#include <QApplication>
#include <QtMath>

// ---------- Matrix3: аффинные преобразования ----------

Matrix3::Matrix3() {
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            m[i][j] = (i == j) ? 1.0 : 0.0;
}

Matrix3 Matrix3::identity() {
    Matrix3 r;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            r.m[i][j] = (i == j) ? 1.0 : 0.0;
    return r;
}

Matrix3 Matrix3::translation(double dx, double dy) {
    Matrix3 r = identity();
    r.m[0][2] = dx;
    r.m[1][2] = dy;
    return r;
}

Matrix3 Matrix3::rotation(double a) {
    Matrix3 r = identity();
    r.m[0][0] =  cos(a); r.m[0][1] = -sin(a);
    r.m[1][0] =  sin(a); r.m[1][1] =  cos(a);
    return r;
}

Matrix3 Matrix3::operator*(const Matrix3 &other) const {
    Matrix3 r;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) {
            double s = 0.0;
            for (int k = 0; k < 3; ++k)
                s += m[i][k] * other.m[k][j];
            r.m[i][j] = s;
        }
    return r;
}

void Matrix3::apply(double &x, double &y) const {
    double nx = m[0][0] * x + m[0][1] * y + m[0][2];
    double ny = m[1][0] * x + m[1][1] * y + m[1][2];
    x = nx;
    y = ny;
}

// ---------- Snake ----------

Snake::Snake(QWidget *parent) : QWidget(parent) {
    setWindowTitle("Snake");
    resize(B_WIDTH, B_HEIGHT);
    setFocusPolicy(Qt::StrongFocus);

    loadImages();
    initGame();
}

void Snake::loadImages() {
    dot.load("dot_1.png");
    head.load("head.png");
    apple.load("apple.png");

    // масштабируем изображения до нужных размеров (возвращает новую копию)
    dot   = dot.scaled(DOT_SIZE, DOT_SIZE);
    head  = head.scaled(DOT_SIZE, DOT_SIZE);
    apple = apple.scaled(APPLE_SIZE, APPLE_SIZE);

    if (dot.isNull() || head.isNull() || apple.isNull())
    qWarning("Failed to load the image");
}

void Snake::initGame() {
    dots = 3;

    for (int z = 0; z < dots; ++z) {
        x[z] = 300 - z * DOT_SIZE;
        y[z] = 300;
    }

    angle = 0.0;
    stepDelay = DELAY;
    updateMoveMatrix();
    locateApple();

    inGame = true;
    timerId = startTimer(stepDelay);
    blinkTimerId = startTimer(500);        // тик каждые полсекунды — мигание

    appleVisible = true;
    inGame = true;
}

void Snake::locateApple() {
    apple_x = QRandomGenerator::global()->bounded(RAND_POS) * DOT_SIZE;
    apple_y = QRandomGenerator::global()->bounded(RAND_POS) * DOT_SIZE;
}

// Пересчитать матрицу перемещения по текущему углу
void Snake::updateMoveMatrix() {
    // вектор шага (DOT_SIZE, 0) поворачиваем матрицей поворота R(angle)
    Matrix3 rot = Matrix3::rotation(angle);
    double dx = DOT_SIZE;
    double dy = 0.0;
    rot.apply(dx, dy);

    // матрица перемещения: сдвиг на повёрнутый вектор шага
    moveMatrix = Matrix3::translation(dx, dy);
}

void Snake::move() {
    // тело: каждая часть встаёт на место предыдущей
    for (int i = dots - 1; i > 0; --i) {
        x[i] = x[i - 1];
        y[i] = y[i - 1];
    }

    // голова: применяем аффинную матрицу перемещения
    moveMatrix.apply(x[0], y[0]);
}

void Snake::checkApple() {
    double hx = x[0] + DOT_SIZE / 2.0;
    double hy = y[0] + DOT_SIZE / 2.0;
    double ax = apple_x + APPLE_SIZE / 2.0;
    double ay = apple_y + APPLE_SIZE / 2.0;

    double dist2 = (hx - ax) * (hx - ax) + (hy - ay) * (hy - ay);

    if (dist2 < DOT_SIZE * DOT_SIZE) {
        if (dots < ALL_DOTS)
            ++dots;
        locateApple();
    }
}

void Snake::checkCollision() {
    // столкновение со стеной
    if (x[0] < 0 || x[0] > B_WIDTH - DOT_SIZE ||
        y[0] < 0 || y[0] > B_HEIGHT - DOT_SIZE) {
        inGame = false;
    }

    // столкновение с телом: голова сблизилась с одним из сегментов
    for (int i = dots - 1; i > 2; --i) {
        double dx = x[0] - x[i];
        double dy = y[0] - y[i];
        if (dx * dx + dy * dy < (DOT_SIZE * 0.75) * (DOT_SIZE * 0.75)) {
            inGame = false;
            break;
        }
    }

    if (!inGame) {
        killTimer(timerId);
        killTimer(blinkTimerId);
        timerId = 0;
        blinkTimerId = 0;
    }
}

void Snake::setSpeed(int delay) {
    if (delay < 20)
        delay = 20;
    if (delay != stepDelay) {
        killTimer(timerId);
        stepDelay = delay;
        timerId = startTimer(stepDelay);
    }
}

void Snake::keyPressEvent(QKeyEvent *e) {
    int key = e->key();

    if (!inGame && (key == Qt::Key_Space))
        initGame();

    if (key == Qt::Key_Left)
        angle -= ANGLE_STEP;          // произвольный угол курсом
    else if (key == Qt::Key_Right)
        angle += ANGLE_STEP;

    updateMoveMatrix();

    if (key == Qt::Key_Up)
        setSpeed(stepDelay - 20);     // быстрее
    else if (key == Qt::Key_Down)
        setSpeed(stepDelay + 20);     // медленнее
}

void Snake::timerEvent(QTimerEvent *e) {
    if (e->timerId() == timerId && inGame) {
        checkApple();
        checkCollision();
        move();
        update();                   // перерисовка игрового поля
    } else if (e->timerId() == blinkTimerId) {
        blink();
    }
}

void Snake::blink() {
    appleVisible = !appleVisible;   // переключили флажок: было видно — стало нет
    update();
}

void Snake::paintEvent(QPaintEvent *e) {
    Q_UNUSED(e)

    QPainter painter(this);

    if (inGame) {
        
        if (appleVisible) {
        painter.drawPixmap(static_cast<int>(apple_x), static_cast<int>(apple_y), apple);
        }
        // тело — от хвоста к голове
        for (int i = dots - 1; i > 0; --i) {
            painter.drawPixmap(static_cast<int>(x[i]),
                               static_cast<int>(y[i]), dot);
        }

        // голова — повёрнута по курсу движения
        painter.save();
        painter.translate(x[0] + DOT_SIZE / 2.0, y[0] + DOT_SIZE / 2.0);
        painter.rotate(qRadiansToDegrees(angle));
        painter.drawPixmap(-DOT_SIZE / 2, -DOT_SIZE / 2, head);
        painter.restore();
        
    } else {
        painter.fillRect(rect(), Qt::black);
        painter.setPen(Qt::white);
        painter.setFont(QFont("Degular", 18, QFont::Bold));
        painter.drawText(rect(), Qt::AlignCenter, "Game over");
    }
}