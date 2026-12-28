#pragma once
#include <QElapsedTimer>
#include <QGraphicsView>
#include <QTimer>
#include <array>
#include "bird.h"
#include "pipe.h"
#include "audio.h"
#include "scenery.h"

class QSettings;

class Game : public QGraphicsView {
    Q_OBJECT
public:
    explicit Game(QWidget* parent = nullptr, QSettings* records = nullptr);
protected:
    void keyPressEvent(QKeyEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseDoubleClickEvent(QMouseEvent*) override;
    void resizeEvent(QResizeEvent*) override;
    void closeEvent(QCloseEvent*) override;
    void drawForeground(QPainter*, const QRectF&) override;
private:
    friend class Regression;
    enum class State { Ready, Running, Dying, GameOver };
    void restartGame();
    void gameLoop();
    void advance(qreal frames);
    void hit();
    void animateDeath(qreal ms);
    void showScore();
    void updateBest();
    void selectLevel(int next);
    void updateCelebration(qreal frames);
    World::Difficulty mode() const { return World::Levels[level]; }
    void jump();
    void toggleSound();
    void enterCode(int key);
    void returnHome();
    void endRound();

    Audio audio;
    State state = State::Ready;
    Bird* bird;
    Scenery* scenery;
    bool gold = false, shades = false, hust = false;
    QString code, joke;
    int birdClicks = 0, zeroStreak = 0, lastJoke = -1;
    QList<Pipe*> pipes;
    QGraphicsPixmapItem *ground, *ready, *ending;
    QGraphicsPathItem* scoreText;
    int score = 0;
    int level = 0;
    QSettings* records;
    std::array<int,3> best{};
    qreal celebrationLeft = 0;
    QPixmap celebration;
    qreal deathY = 0, deathAngle = 0;
    QTimer timer;
    QElapsedTimer clock;
    qint64 lastUpdate = 0;
};
