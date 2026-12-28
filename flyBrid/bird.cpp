#include "bird.h"
#include "world.h"
#include <QPainter>
#include <cmath>

Bird::Bird() {
    setStyle(false, false);
    QPixmap badge(38,24);
    badge.fill(Qt::transparent);
    QPainter p(&badge);
    p.setRenderHint(QPainter::Antialiasing, false);
    p.setPen(QPen(QColor("#543847"),3,Qt::SolidLine,Qt::SquareCap,Qt::RoundJoin));
    p.setBrush(QColor("#ffcb29"));
    p.drawPolygon(QPolygon{{2,5},{11,12},{19,2},{27,12},{36,5},{32,22},{6,22}});
    p.fillRect(8,17,22,3,QColor("#fff49c"));
    p.fillRect(16,12,6,6,QColor("#e34751"));
    p.end();
    crown = new QGraphicsPixmapItem(badge,this);
    crown->setPos(9,-19);
    setTransformOriginPoint(World::BirdSize / 2, World::BirdSize / 2);
    reset();
}

void Bird::setStyle(bool gold, bool shades) {
    const char* poses[] = {"mid", "up", "down"};
    for (int i = 0; i < 3; ++i) {
        const auto path = QString(":/assets/images/bluebird-%1flap.png").arg(poses[i]);
        auto image = QImage(path).convertToFormat(QImage::Format_ARGB32);
        if (gold) {
            for (int y=0; y<image.height(); ++y) for (int x=0; x<image.width(); ++x) {
                auto c = image.pixelColor(x,y);
                if (c.blue()>200 && c.red()<100)
                    image.setPixelColor(x,y,QColor(c.green()<180 ? "#ee911e" :
                                                   c.green()<200 ? "#ffcb31" : "#fff68f"));
            }
        }
        wings[i] = QPixmap::fromImage(image).scaled(World::BirdSize, World::BirdSize);
        if (shades) {
            QPainter p(&wings[i]);
            const QColor frame("#231c36"), glint("#74e8fa");
            p.fillRect(9,12,48,4,frame);
            for (int x : {24,42}) {
                p.fillRect(x,13,15,10,frame);
                p.fillRect(x+3,23,9,3,frame);
                p.fillRect(x+3,15,3,3,glint);
                p.fillRect(x+6,18,3,3,glint);
            }
        }
    }
    setPixmap(wings[0]);
}

void Bird::reset() {
    setCrowned(false);
    velocity = phase = 0;
    setRotation(0);
    setPixmap(wings[0]);
    setPos(420, 360);
}

void Bird::flap() {
    velocity = World::Lift;
    phase = 0;
    setPixmap(wings[1]);
}

void Bird::updatePosition(qreal frames) {
    // 按 60 Hz 参考步长积分。拆分同一段时间时，位移与速度保持一致。
    const qreal nextY = y() + velocity * frames + 0.5 * World::Gravity * frames * (frames + 1);
    velocity += World::Gravity * frames;
    setY(qMax(0.0, nextY));
    if (nextY < 0) velocity = 0;
    phase = std::fmod(phase + frames, 16.0);
    constexpr int cycle[] = {1, 0, 2, 0};
    const QPixmap& pose = wings[cycle[int(phase / 4)]];
    if (pixmap().cacheKey() != pose.cacheKey()) setPixmap(pose);
    // 跳跃立即生效，姿态平滑跟随，避免连按时突然翻转。
    const qreal target = qBound(-15.0, velocity * 3.2, 35.0);
    const qreal limit = 4.0 * frames;
    setRotation(rotation() + qBound(-limit, target - rotation(), limit));
}

QRectF Bird::hitBox() const {
    // 姿态旋转不改变判定框，四边各内收 10%。
    constexpr qreal margin = World::BirdSize * 0.1;
    return boundingRect().adjusted(margin, margin, -margin, -margin).translated(pos());
}
