#include "game.h"
#include <QCloseEvent>
#include <QGraphicsScene>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QRandomGenerator>
#include <QSettings>
#include <cmath>

namespace {
const QColor ink("#543847");
const QColor sky("#4CB4CF");
const QRect soundButton(World::Width-172, World::Height-70, 152, 52);
const QRect startButton(438,326,404,61);
const QColor accents[] = {"#a3eb82","#ffce57","#ff9678"};
const QString levelNames[] = {"简单","中等","困难"};
const QString recordKeys[] = {"best/easy","best/medium","best/hard"};
const QRect celebrationArea(240,636,800,84);
constexpr int celebrationFrames=126;

QRect levelButton(int i) { return QRect(361+192*i,217,174,86); }

QPainterPath lettering(QString text, int size, bool latin = false) {
    QFont font(latin ? "Arial Black" : "Microsoft YaHei UI");
    font.setPixelSize(size);
    font.setBold(true);
    QPainterPath path;
    path.addText(0, 0, font, text);
    return path.translated(-path.boundingRect().center());
}

void label(QPainter& p, QPointF center, const QString& text, int size,
           QColor fill, int stroke = 0, bool latin = false) {
    auto path = lettering(text, size, latin).translated(center);
    if (stroke) {
        p.strokePath(path.translated(0, stroke/2), QPen(ink, stroke, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.strokePath(path, QPen(ink, stroke, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    }
    p.fillPath(path, fill);
}

void button(QPainter& p, QRect area, QColor color) {
    p.setPen(QPen(ink,4));
    p.setBrush(color.darker(140));
    p.drawRoundedRect(area.translated(0,6),11,11);
    p.setBrush(color);
    p.drawRoundedRect(area,11,11);
    p.setPen(QPen(QColor(255,255,255,155),3,Qt::SolidLine,Qt::RoundCap));
    p.drawLine(area.topLeft()+QPoint(11,5),area.topRight()+QPoint(-11,5));
}

QPixmap banner(bool over, int selected=0, const std::array<int,3>& best={}) {
    QPixmap image(620, 340);
    image.fill(Qt::transparent);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    if (!over) {
        label(p, {310,48}, "FlyBird", 96, QColor("#FFDF58"), 11, true);
        p.translate(-330,-102);
        for(int i=0;i<3;++i) {
            const auto r=levelButton(i);
            const bool active=i==selected;
            button(p,r,active ? accents[i] : QColor("#fff6d7"));
            p.setPen(Qt::NoPen);
            p.setBrush(ink);
            p.drawRoundedRect(r.x()+14,r.y()+13,32,32,6,6);
            label(p,{r.x()+30.,246},QString::number(i+1),19,Qt::white,0,true);
            label(p,{r.x()+89.,246},levelNames[i],25,ink);
            if (active) {
                p.setPen(QPen(ink,5,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
                p.drawPolyline(QPolygon{{r.x()+132,246},{r.x()+140,254},{r.x()+155,237}});
            }
            p.fillRect(r.x()+14,268,r.width()-28,2,QColor(84,56,71,60));
            const auto value=QString::number(best[i]);
            const int size=qMin(21,205/(value.size()+4));
            label(p,{r.x()+87.,286},QString("最高分  %1").arg(value),size,ink);
        }
        button(p,startButton,QColor("#ffdf58"));
        label(p,{640,356},"按空格或点击开始",30,ink);
        label(p,{640,418},"← → 选择难度     空格或左键跳跃     Esc 退出",22,Qt::white,5);
        return image;
    }
    p.drawPixmap(118, 12, 384, 84, QPixmap(":/assets/images/gameover.png"));
    p.setPen(QPen(ink, 5));
    p.setBrush(QColor("#C99244"));
    p.drawRoundedRect(98, 146, 424, 89, 14, 14);
    p.setBrush(QColor("#FFF2B9"));
    p.drawRoundedRect(98, 137, 424, 89, 14, 14);
    label(p, {310,181}, "按 R 或空格键重新开始", 31, ink);
    label(p, {310,278}, "B  返回首页     Esc  退出游戏", 23, Qt::white, 5);
    return image;
}

QPixmap award(int score) {
    QString message;
    switch(score) {
    case World::SunsetScore: message="恭喜！飞进晚霞啦"; break;
    case World::NightScore: message="太棒了！点亮整片星空"; break;
    case World::CrownScore: message="恭喜加冕，飞行之王！"; break;
    case World::RainbowScore: message="恭喜！解锁彩虹尾迹"; break;
    case 50: message="半百达成，飞得漂亮！"; break;
    case 100: message="恭喜破百！天空传奇"; break;
    default: message="飞得漂亮，再接再厉！"; break;
    }
    QPixmap ribbon(540,68);
    ribbon.fill(Qt::transparent);
    QPainter p(&ribbon);
    p.setRenderHint(QPainter::Antialiasing);
    button(p,{4,3,532,54},QColor("#fff3be"));
    p.setBrush(QColor("#ffca37"));
    p.setPen(QPen(ink,2,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    for (int x : {38,502}) {
        p.save();
        p.translate(x,30);
        p.drawPolygon(QPolygon{{0,-17},{5,-6},{17,-5},{9,4},{11,16},{0,10},
                               {-11,16},{-9,4},{-17,-5},{-5,-6}});
        p.restore();
    }
    label(p,{270,30},QString("%1 分    %2").arg(score).arg(message),26,ink);
    return ribbon;
}

QPixmap terrain() {
    QPixmap tile(World::Width + World::Tile, World::Height - World::Ground);
    tile.fill(QColor("#DED895"));
    QPainter p(&tile);
    p.fillRect(0, 0, tile.width(), 42, ink);
    p.fillRect(0, 4, tile.width(), 6, QColor("#E4FD8B"));
    p.fillRect(0, 10, tile.width(), 24, QColor("#73BF2E"));
    p.fillRect(0, 34, tile.width(), 5, QColor("#558022"));
    p.fillRect(0, 42, tile.width(), 6, QColor("#D7A84C"));
    for (int x=-World::Tile; x<tile.width(); x+=World::Tile) {
        QPolygon stripe;
        stripe << QPoint(x,34) << QPoint(x+24,10) << QPoint(x+56,10) << QPoint(x+32,34);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#9CE659"));
        p.drawPolygon(stripe);
        p.fillRect(x+7, 63, 10, 5, QColor("#CDC17A"));
        p.fillRect(x+39, 98, 8, 5, QColor("#EEE5AE"));
    }
    return tile;
}

QPixmap landscape() {
    QPixmap bg(World::Width, World::Height);
    bg.fill(sky);
    QPainter p(&bg);
    QImage horizon(":/assets/images/background-day.png");
    const QColor oldSky = horizon.pixelColor(0, 0);
    // 沿用工程中的远景像素素材，统一天空色。
    for (int y=294; y<410; ++y)
        for (int x=0; x<horizon.width(); ++x)
            if (horizon.pixelColor(x,y)==oldSky) horizon.setPixelColor(x,y,sky);
    for (int x=0; x<bg.width(); x+=576)
        p.drawImage(QRect(x,358,576,232), horizon, QRect(0,294,288,116));
    for (const auto& pos : {QPoint(84,180), QPoint(965,119), QPoint(1078,302), QPoint(222,78)}) {
        p.save();
        p.translate(pos);
        const int w = pos.y() < 100 ? 76 : 128;
        p.fillRect(0,0,w,10,QColor("#C7F2EA"));
        p.fillRect(8,-10,w-16,17,QColor("#E8FFF1"));
        p.fillRect(w/4,-20,w/2,18,QColor("#E8FFF1"));
        p.fillRect(w/3,-27,w/4,10,QColor("#E8FFF1"));
        p.restore();
    }
    return bg;
}
}

Game::Game(QWidget* parent, QSettings* storage) : QGraphicsView(parent), records(storage) {
    if (records) {
        for (int i=0;i<3;++i)
            best[i]=qMax(0,records->value(recordKeys[i],0).toInt());
    }
    auto* board = new QGraphicsScene(0, 0, World::Width, World::Height, this);
    setScene(board);
    setWindowTitle("FlyBird · Spring");
    setWindowIcon(QIcon(":/assets/images/bluebird-upflap.png"));
    setFrameShape(QFrame::NoFrame);
    setRenderHint(QPainter::Antialiasing);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setBackgroundBrush(sky);
    setMinimumSize(480, 270);
    resize(World::Width, World::Height);
    scenery = new Scenery(landscape());
    board->addItem(scenery);
    ground = board->addPixmap(terrain());
    ground->setPos(0, World::Ground);
    ground->setZValue(1);
    bird = new Bird;
    bird->setZValue(2);
    board->addItem(bird);
    bird->setPos((World::Width-World::BirdSize)/2, 442);
    ready = board->addPixmap(banner(false,level,best));
    ending = board->addPixmap(banner(true));
    for (auto* item : {ready, ending}) {
        item->setPos((World::Width-item->pixmap().width())/2, 102);
        item->setZValue(3);
    }
    ending->hide();
    scoreText = board->addPath({}, QPen(ink, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin), Qt::white);
    scoreText->setZValue(4);
    scoreText->setPos(World::Width / 2, 56);
    scoreText->hide();
    timer.setTimerType(Qt::PreciseTimer);
    timer.setInterval(16);
    connect(&timer, &QTimer::timeout, this, &Game::gameLoop);
    audio.play(Audio::Music);
}

void Game::drawForeground(QPainter* painter, const QRectF& rect) {
    QGraphicsView::drawForeground(painter, rect);
    auto& p = *painter;
    if (state==State::Ready) {
        if (hust) {
            p.save();
            p.translate(World::Width/2,57);
            p.setPen(QPen(ink,4,Qt::SolidLine,Qt::SquareCap,Qt::RoundJoin));
            p.setBrush(QColor("#c84e48"));
            for (int side : {-1,1}) {
                p.save();
                p.scale(side,1);
                p.drawPolygon(QPolygon{{286,-14},{356,-14},{341,9},{356,33},{281,33},{281,-14}});
                p.restore();
            }
            p.setBrush(QColor("#ffecae"));
            p.drawRoundedRect(-307,-27,614,52,8,8);
            label(p,{0,0},"HUST   愿你从喻家山起飞，飞向星辰大海！",26,ink);
            p.restore();
        }
        if (birdClicks) {
            for (int i=0; i<5; ++i)
                p.fillRect(608+14*i,514,9,9,i<birdClicks ? QColor("#ffca29") : ink);
        }
        if (gold || shades)
            label(p,{640,671},gold && shades ? "金色小鸟  +  像素墨镜" :
                 gold ? "金色小鸟" : "像素墨镜",25,Qt::white,5);
    } else {
        if (rect.intersects(QRect(15,640,165,75))) {
            p.save();
            button(p,{21,650,128,45},accents[level]);
            label(p,{85,673},levelNames[level],22,ink);
            p.restore();
        }
        if (state==State::GameOver && !joke.isEmpty())
            label(p,{640,671},joke,27,Qt::white,5);
        if (celebrationLeft>0 && rect.intersects(celebrationArea)) {
            const qreal t=qMin(1.,(celebrationFrames-celebrationLeft)/17.);
            const qreal scale=1.-.24*std::pow(1.-t,2)*std::cos(5*t);
            p.save();
            p.setOpacity(qMin(1.,celebrationLeft/22.));
            p.translate(640,675+19*(1.-t));
            p.scale(scale,scale);
            p.drawPixmap(-270,-34,celebration);
            p.restore();
        }
    }
    if (!rect.intersects(soundButton)) return;
    p.save();
    p.translate(soundButton.topLeft());
    p.setPen(QPen(ink, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(QColor("#C99244"));
    p.drawRoundedRect(1, 5, 150, 46, 10, 10);
    p.setBrush(QColor("#FFF2B9"));
    p.drawRoundedRect(1, 1, 150, 46, 10, 10);
    p.setBrush(ink);
    p.drawPolygon(QPolygon{{15,20},{21,20},{29,13},{29,35},{21,28},{15,28}});
    p.setBrush(Qt::NoBrush);
    if (audio.isMuted() || !audio.available()) {
        p.drawLine(36,20,44,28);
        p.drawLine(36,28,44,20);
    } else {
        p.drawArc(23,15,15,18,-50*16,100*16);
        p.drawArc(19,9,26,30,-50*16,100*16);
    }
    const auto text = !audio.available() ? "无音频" : audio.isMuted() ? "M  开启" : "M  静音";
    label(p, {97,24}, text, 22, ink);
    p.restore();
}

void Game::jump() {
    bird->flap();
    audio.play(Audio::Flap);
}

void Game::toggleSound() {
    audio.toggleMute();
    viewport()->update();
}

void Game::resizeEvent(QResizeEvent* event) {
    QGraphicsView::resizeEvent(event);
    const qreal s = qMin(viewport()->width()/qreal(World::Width), viewport()->height()/qreal(World::Height));
    setTransform(QTransform::fromScale(s, s));
}

void Game::closeEvent(QCloseEvent* e) {
    timer.stop();
    audio.stop();
    if (records) records->sync();
    QGraphicsView::closeEvent(e);
}

void Game::keyPressEvent(QKeyEvent* event) {
    if (event->isAutoRepeat()) return;
    if (event->key() == Qt::Key_Escape) {
        close();
    } else if (event->key() == Qt::Key_M) {
        toggleSound();
    } else if (event->key() == Qt::Key_Space) {
        if (state == State::Ready || state == State::GameOver) restartGame();
        else if (state == State::Running) jump();
    } else if (event->key() == Qt::Key_R && state == State::GameOver) {
        restartGame();
    } else if (event->key() == Qt::Key_B && state == State::GameOver) {
        returnHome();
    } else if (state==State::Ready && event->key()>=Qt::Key_1 && event->key()<=Qt::Key_3) {
        selectLevel(event->key()-Qt::Key_1);
    } else if (state==State::Ready && (event->key()==Qt::Key_Left || event->key()==Qt::Key_Right)) {
        selectLevel((level+(event->key()==Qt::Key_Left ? 2 : 1))%3);
    } else if (state == State::Ready) {
        enterCode(event->key());
    }
}

void Game::selectLevel(int next) {
    level=next;
    code.clear();
    birdClicks=0;
    ready->setPixmap(banner(false,level,best));
    viewport()->update();
}

void Game::enterCode(int key) {
    if (key<Qt::Key_A || key>Qt::Key_Z) { code.clear(); return; }
    code=(code+QChar(ushort(key))).right(4);
    if (code.endsWith("FLY")) {
        gold=!gold;
        bird->setStyle(gold,shades);
    } else if (code=="HUST") {
        hust=!hust;
    } else return;
    code.clear();
    viewport()->update();
}

void Game::mouseDoubleClickEvent(QMouseEvent* event) {
    // Qt 将快速双击的第二次按下单独发送。
    mousePressEvent(event);
}

void Game::mousePressEvent(QMouseEvent* event) {
    if (event->button()==Qt::LeftButton) {
        const auto pos=mapToScene(event->pos());
        if (state==State::Ready) {
            for (int i=0;i<3;++i) {
                if (levelButton(i).contains(pos.toPoint())) {
                    selectLevel(i);
                    event->accept();
                    return;
                }
            }
            if (startButton.contains(pos.toPoint())) {
                restartGame();
                event->accept();
                return;
            }
            if (bird->sceneBoundingRect().contains(pos)) {
                if (++birdClicks==5) {
                    birdClicks=0;
                    shades=!shades;
                    bird->setStyle(gold,shades);
                }
            } else birdClicks=0;
            viewport()->update();
        }
        if (soundButton.contains(pos.toPoint())) toggleSound();
        else if (state==State::Running) jump();
    }
    event->accept();
}

void Game::updateBest() {
    if (score<=best[level]) return;
    best[level]=score;
    if (records) records->setValue(recordKeys[level],score);
}

void Game::showScore() {
    bird->setCrowned(score>=World::CrownScore);
    if (score>0 && score%10==0) {
        celebration=award(score);
        celebrationLeft=celebrationFrames;
        scene()->update(celebrationArea);
    }
    scoreText->setPath(lettering(QString::number(score), 48, true));
    scoreText->show();
}

void Game::updateCelebration(qreal frames) {
    if (celebrationLeft<=0) return;
    celebrationLeft=qMax(0.,celebrationLeft-frames);
    scene()->update(celebrationArea);
}

void Game::returnHome() {
    qDeleteAll(pipes);
    pipes.clear();
    scenery->reset(false);
    bird->reset();
    bird->setPos((World::Width-World::BirdSize)/2,442);
    ground->setX(0);
    scoreText->hide();
    ending->hide();
    ready->setPixmap(banner(false,level,best));
    ready->show();
    state=State::Ready;
    score=0;
    audio.play(Audio::Music);
    viewport()->update();
}

void Game::restartGame() {
    qDeleteAll(pipes);
    pipes.clear();
    ready->hide();
    ending->hide();
    code.clear();
    birdClicks=0;
    joke.clear();
    celebrationLeft=0;
    scenery->reset(QRandomGenerator::global()->bounded(World::VisitorOdds)==0);
    bird->reset();
    ground->setX(0);
    score = 0;
    showScore();
    state = State::Running;
    audio.play(Audio::Music);
    clock.start();
    lastUpdate = 0;
    timer.start();
    viewport()->update();
}

void Game::hit() {
    updateCelebration(celebrationLeft);
    state = State::Dying;
    audio.play(Audio::Hit);
    deathY = bird->y();
    deathAngle = bird->rotation();
    clock.restart();
}

void Game::animateDeath(qreal ms) {
    const qreal t = qMin(ms / World::DeathMs, 1.0);
    bird->setY(deathY + (World::Ground - World::BirdSize - deathY) * t*t);
    bird->setRotation(deathAngle + (180 - deathAngle)*t);
    if (t >= 1 && state==State::Dying) endRound();
}

void Game::endRound() {
    timer.stop();
    state=State::GameOver;
    ending->show();
    audio.play(Audio::Over);
    zeroStreak = score ? 0 : qMin(3,zeroStreak+1);
    if (zeroStreak==3) {
        static const QStringList lines{
            "这根管道是不是针对你？","小鸟申请更换驾驶员。","落地满分，飞行零分。",
            "没关系，地球引力太强了。","经测试，管道质量合格。"};
        const int count=int(lines.size());
        lastJoke=(lastJoke+1+QRandomGenerator::global()->bounded(count-(lastJoke>=0)))%count;
        joke=lines[lastJoke];
        viewport()->update();
    }
}

void Game::gameLoop() {
    if (state == State::Dying) {
        animateDeath(clock.elapsed());
        return;
    }
    const qint64 now = clock.nsecsElapsed();
    // 定时器只负责唤醒。按实际耗时运动，分步检测以避免卡顿时穿越障碍。
    qreal frames = qMin(6.0, (now - lastUpdate) * 60.0 / 1e9);
    lastUpdate = now;
    while (state == State::Running && frames > 0) {
        const qreal step = qMin(frames, 1.0);
        advance(step);
        frames -= step;
    }
}

void Game::advance(qreal frames) {
    updateCelebration(frames);
    bird->updatePosition(frames);
    if (bird->y() + World::BirdSize >= World::Ground) {
        bird->setY(World::Ground - World::BirdSize);
        hit();
        return;
    }
    const auto difficulty=mode();
    const qreal distance = difficulty.speed * frames;
    ground->setX(std::fmod(ground->x()-distance, qreal(World::Tile)));
    if (pipes.isEmpty() || pipes.last()->x() - distance <= World::Width - difficulty.spacing) {
        auto* pipe = new Pipe(pipes.isEmpty() ? -1 : pipes.last()->top(),difficulty);
        // 提前一帧生成，正常间距不受帧长影响。断档后也只能从右侧补入。
        if (!pipes.isEmpty()) pipe->setX(qMax(qreal(World::Width), pipes.last()->x() + difficulty.spacing));
        pipes.append(pipe);
        scene()->addItem(pipe);
    }
    const QRectF box = bird->hitBox();
    for (Pipe* pipe : pipes) pipe->moveBy(-distance, 0);
    // 同一更新内先判碰撞，再计分。上下管之间的空隙不属于碰撞区域。
    for (Pipe* pipe : pipes) {
        if (pipe->x() < box.right() && pipe->rightEdge() > box.left()
                && pipe->shape().intersects(box.translated(-pipe->pos()))) {
            hit();
            return;
        }
    }
    for (Pipe* pipe : pipes) {
        if (!pipe->isPassed && pipe->rightEdge() < box.center().x()) {
            pipe->isPassed = true;
            ++score;
            updateBest();
            audio.play(Audio::Score);
            showScore();
        }
    }
    while (!pipes.isEmpty() && pipes.first()->rightEdge() < 0) delete pipes.takeFirst();
    scenery->advance(frames,score,bird->hitBox().center());
}

