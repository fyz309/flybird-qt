#include "scenery.h"
#include "world.h"
#include <QPainter>
#include <QRandomGenerator>
#include <cmath>

namespace {
void star(QPainter& p, int x, int y, int r, const QColor& color) {
    p.fillRect(x-r,y-1,2*r,2,color);
    p.fillRect(x-1,y-r,2,2*r,color);
    if (r>3) p.fillRect(x-2,y-2,4,4,color);
}

QPixmap twilight(bool night) {
    QPixmap layer(World::Width,World::Ground);
    QPainter p(&layer);
    QLinearGradient sky(0,0,0,World::Ground);
    sky.setColorAt(0,QColor(night ? "#191941" : "#965392"));
    sky.setColorAt(.48,QColor(night ? "#354286" : "#ff885f"));
    sky.setColorAt(.8,QColor(night ? "#65569b" : "#ffdb89"));
    sky.setColorAt(1,QColor(night ? "#c87eb1" : "#ffe89e"));
    p.fillRect(layer.rect(),sky);
    const int x=night ? 1080 : 930, y=night ? 116 : 347;
    const int r = night ? 47 : 87;
    for (int i=3;i>=1;--i) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255,237,176,16));
        p.drawEllipse(QPoint(x,y),r+i*13,r+i*13);
    }
    for (int dy=-r;dy<r;dy+=4) {
        const int half=4*qRound(std::sqrt(r*r-dy*dy)/4);
        if (!night && dy>8 && dy%16==0) continue;
        p.fillRect(x-half,y+dy,2*half,4,QColor(night ? "#fff6cc" : "#fff4ac"));
    }
    if (night) {
        for (QPoint q : {QPoint(-26,-18),QPoint(12,21),QPoint(-6,29)}) {
            p.fillRect(x+q.x(),y+q.y(),12,8,QColor("#f4deac"));
            p.fillRect(x+q.x()+3,y+q.y()-3,6,14,QColor("#f4deac"));
        }
        // 固定星图，避免重绘时星星跳动。
        QRandomGenerator rng(418);
        for (int i=0;i<105;++i) {
            int sx=rng.bounded(World::Width), sy=rng.bounded(360);
            if (std::hypot(sx-x,sy-y)>68)
                star(p,sx,sy,i%9 ? 1 : 4,QColor(215,239,255,rng.bounded(95,240)));
        }
    }
    for (QPoint cloud : {QPoint(84,175),QPoint(384,292),QPoint(758,98),QPoint(1096,315)}) {
        QColor color=night ? QColor(141,142,219,94) : QColor(255,207,158,167);
        p.fillRect(cloud.x(),cloud.y(),136,8,color);
        p.fillRect(cloud.x()+18,cloud.y()-8,98,8,color);
        p.fillRect(cloud.x()+40,cloud.y()-18,45,10,color);
        p.fillRect(cloud.x()-24,cloud.y()+17,64,4,color);
    }
    auto horizon=QImage(":/assets/images/background-day.png").convertToFormat(QImage::Format_ARGB32);
    const auto original=horizon.pixel(0,0);
    for (int j=294;j<410;++j) for (int i=0;i<horizon.width();++i) {
        auto c=horizon.pixel(i,j);
        if (c==original) { horizon.setPixel(i,j,0); continue; }
        const double t=qBound(0.,(qRed(c)-86)/150.,1.);
        const QColor back=night ? QColor("#272345") : QColor("#803962");
        const QColor front=night ? QColor("#8278b2") : QColor("#ffbd84");
        horizon.setPixel(i,j,qRgb(back.red()+(front.red()-back.red())*t,
                                    back.green()+(front.green()-back.green())*t,
                                    back.blue()+(front.blue()-back.blue())*t));
    }
    for(int i=0;i<World::Width;i+=576)
        p.drawImage(QRect(i,358,576,232),horizon,QRect(0,294,288,116));
    return layer;
}
}

Scenery::Scenery(const QPixmap& original) : day(original) {
    // 仅在首次创建窗口时生成两个静态背景。
    static const QPixmap sunset=twilight(false), stars=twilight(true);
    dusk=sunset;
    night=stars;
    setZValue(-2);
}

QRectF Scenery::boundingRect() const { return QRectF(0,0,World::Width,World::Ground); }

void Scenery::reset(bool visitor) {
    elapsed=nightTime=light=0;
    visitorStart=visitor ? QRandomGenerator::global()->bounded(30,91) : -1;
    trail.clear();
    update();
}

void Scenery::advance(qreal frames, int score, const QPointF& center) {
    elapsed+=frames;
    const qreal target=score>=World::NightScore ? 2 : score>=World::SunsetScore ? 1 : 0;
    if (light<target) {
        light=qMin(target,light+frames/108.);
        update();
    }
    if (score>=World::NightScore) {
        nightTime+=frames;
        update(QRectF(0,0,World::Width,352));
    }
    if (visitorStart>=0 && elapsed>=visitorStart) {
        update(QRectF(0,52,World::Width,126));
        if (elapsed-visitorStart>=300) visitorStart=-1;
    }
    if (score>=World::RainbowScore) {
        for (auto& point : trail) point.rx()-=frames*4;
        while (!trail.empty() && trail.front().x()<-10) trail.pop_front();
        if (trail.empty() || center.x()-trail.back().x()>=4) trail.push_back(center);
        update(QRectF(0,0,center.x()+10,World::Ground));
    }
}

void Scenery::drawNight(QPainter& p) const {
    for (int i=0;i<16;++i) {
        const double glow=.5+.5*std::sin(nightTime*.043+i*7.);
        star(p,(85+i*347)%1240,28+(137*i)%255,2+int(glow*4),
             QColor(255,248,201,70+int(glow*185)));
    }
    const qreal t=std::fmod(nightTime+315.,465.)/59.;
    if (t>=1) return;
    const int x=int(784-t*414), y=int(42+t*222);
    for (int i=1;i<25;++i)
        p.fillRect(x+4*i,y-2*i,5,3,QColor(183,233,255,200-8*i));
    star(p,x,y,6,Qt::white);
}

void Scenery::drawVisitor(QPainter& p) const {
    const qreal t=elapsed-visitorStart;
    if (visitorStart<0 || t<0 || t>=300) return;
    p.save();
    p.translate(qRound(World::Width-(World::Width+88)*t/300.),qRound(91+17*std::sin(t*.06)));
    const QColor edge("#403454"), glass("#98f5e7");
    p.fillRect(26,0,36,26,edge);
    p.fillRect(21,6,46,20,edge);
    p.fillRect(26,9,36,14,glass);
    p.fillRect(30,4,28,16,glass);
    p.fillRect(34,7,6,5,Qt::white);
    p.fillRect(38,12,15,10,QColor("#74c95e"));
    p.fillRect(40,15,3,4,edge);
    p.fillRect(48,15,3,4,edge);
    p.fillRect(9,21,70,23,edge);
    p.fillRect(0,26,88,13,edge);
    p.fillRect(5,29,78,6,QColor("#b7abea"));
    p.fillRect(15,25,58,4,QColor("#fff3fc"));
    p.fillRect(22,39,44,7,edge);
    for (int i=0;i<5;++i)
        p.fillRect(12+14*i,30,8,5,QColor((int(t/8)+i)%2 ? "#ffbf42" : "#ff6794"));
    p.restore();
}

void Scenery::drawTrail(QPainter& p) const {
    static const QColor colors[]={"#ff6570","#ffab50","#ffe56c","#76f198","#5bdaff","#c59aff"};
    // 相邻采样点间填充色带，实际刷新间隔变化时也不会留下断点。
    if (trail.size()<2) return;
    p.setPen(Qt::NoPen);
    for (int i=0;i<6;++i) {
        QLinearGradient fade(0,0,420,0);
        QColor c=colors[i];
        c.setAlpha(0);
        fade.setColorAt(0,c);
        c.setAlpha(232);
        fade.setColorAt(1,c);
        QPolygonF ribbon;
        ribbon.reserve(2*int(trail.size()));
        for (const auto& point : trail) ribbon << point+QPointF(0,-12+4*i);
        for (auto it=trail.rbegin(); it!=trail.rend(); ++it) ribbon << *it+QPointF(0,-8+4*i);
        p.setBrush(fade);
        p.drawPolygon(ribbon);
    }
}

void Scenery::paint(QPainter* painter,const QStyleOptionGraphicsItem*,QWidget*) {
    auto& p=*painter;
    p.save();
    p.setRenderHint(QPainter::Antialiasing,false);
    p.setClipRect(boundingRect(),Qt::IntersectClip);
    auto draw=[&](const QPixmap& layer){ p.drawPixmap(0,0,layer,0,0,World::Width,World::Ground); };
    if (light<1) draw(day);
    if (light>0 && light<2) { p.setOpacity(qMin(1.,light)); draw(dusk); }
    if (light>1) { p.setOpacity(light-1); draw(night); drawNight(p); }
    p.setOpacity(1);
    drawVisitor(p);
    if (!trail.empty()) drawTrail(p);
    p.restore();
}
