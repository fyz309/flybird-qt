#pragma once
#include <QGraphicsPixmapItem>
#include <array>

class Bird : public QGraphicsPixmapItem {
public:
    Bird();
    void reset();
    void flap();
    void setStyle(bool gold, bool shades);
    void setCrowned(bool enabled) { crown->setVisible(enabled); }
    bool crowned() const { return crown->isVisible(); }
    void updatePosition(qreal frames);
    QRectF hitBox() const;
private:
    std::array<QPixmap, 3> wings;
    QGraphicsPixmapItem* crown;
    qreal velocity = 0;
    qreal phase = 0;
};
