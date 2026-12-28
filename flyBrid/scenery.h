#pragma once
#include <QGraphicsItem>
#include <QPixmap>
#include <deque>

// 远景与尾迹只绘制在管道后面，不参与物理和计分。
class Scenery : public QGraphicsItem {
public:
    explicit Scenery(const QPixmap& day);
    QRectF boundingRect() const override;
    void paint(QPainter*, const QStyleOptionGraphicsItem*, QWidget*) override;
    void reset(bool visitor);
    void advance(qreal frames, int score, const QPointF& center);
private:
    friend class Regression;
    void drawNight(QPainter&) const;
    void drawVisitor(QPainter&) const;
    void drawTrail(QPainter&) const;
    QPixmap day, dusk, night;
    qreal light = 0, elapsed = 0, nightTime = 0, visitorStart = -1;
    std::deque<QPointF> trail;
};
