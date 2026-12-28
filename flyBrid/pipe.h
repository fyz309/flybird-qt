#pragma once
#include <QGraphicsItem>
#include "world.h"

class Pipe : public QGraphicsItem {
public:
    explicit Pipe(int previousTop = -1, World::Difficulty mode = World::Levels[0]);
    QRectF boundingRect() const override;
    QPainterPath shape() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) override;
    int top() const { return upper; }
    int gap() const { return opening; }
    qreal rightEdge() const { return x() + World::PipeWidth; }
    bool isPassed = false;
private:
    int upper;
    const int opening;
};
