#include "pipe.h"
#include <QPainter>
#include <QRandomGenerator>

namespace {
constexpr int Cap = 26;
constexpr int Inset = 5;

void stripe(QPainter* p, const QRect& box) {
    const int x = box.x(), y = box.y(), w = box.width(), h = box.height();
    p->fillRect(box, QColor("#543847"));
    p->fillRect(x+3, y+3, w-6, h-6, QColor("#73BF2E"));
    p->fillRect(x+6, y+3, 5, h-6, QColor("#E4FD8B"));
    p->fillRect(x+11, y+3, 6, h-6, QColor("#9CE659"));
    p->fillRect(x+w-16, y+3, 13, h-6, QColor("#558022"));
    p->fillRect(x+w-21, y+3, 3, h-6, QColor("#649E23"));
    p->fillRect(x+3, y+3, w-6, 3, QColor("#CBF47F"));
}
}

Pipe::Pipe(int previousTop, World::Difficulty mode) : opening(mode.gap) {
    const int low = previousTop < 0 ? 100 : qMax(100, previousTop - mode.maxChange);
    const int high = previousTop < 0 ? 350 : qMin(350, previousTop + mode.maxChange);
    upper = QRandomGenerator::global()->bounded(low, high + 1);
    setPos(World::Width, 0);
}

QRectF Pipe::boundingRect() const {
    return {0, 0, World::PipeWidth, World::Ground};
}

QPainterPath Pipe::shape() const {
    const int bottom = upper + opening;
    QPainterPath path;
    path.addRect(Inset, 0, World::PipeWidth-2*Inset, upper-Cap);
    path.addRect(0, upper-Cap, World::PipeWidth, Cap);
    path.addRect(0, bottom, World::PipeWidth, Cap);
    path.addRect(Inset, bottom+Cap, World::PipeWidth-2*Inset, World::Ground-bottom-Cap);
    return path;
}

void Pipe::paint(QPainter* p, const QStyleOptionGraphicsItem*, QWidget*) {
    const int bottom = upper + opening;
    stripe(p, {Inset, 0, World::PipeWidth-2*Inset, upper-Cap});
    stripe(p, {0, upper-Cap, World::PipeWidth, Cap});
    stripe(p, {0, bottom, World::PipeWidth, Cap});
    stripe(p, {Inset, bottom+Cap, World::PipeWidth-2*Inset, World::Ground-bottom-Cap});
}
