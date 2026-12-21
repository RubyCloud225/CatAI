#pragma once

#include "CatModel.hpp"
#include "catai/InferenceSession.hpp"
#include <QElapsedTimer>
#include <QEvent>
#include <QHideEvent>
#include <QImage>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QSizePolicy>
#include <QRadialGradient>
#include <QShowEvent>
#include <QTimer>
#include <QWidget>

namespace catai::desktop {

// Owns the habitat and the animation clock; inference events remain independent
// of rendering. No OpenGL, Qt Quick, external assets or background threads.
class CatBadge final : public QWidget {
    SessionPhase phase_ = SessionPhase::Idle;
    QTimer timer_;
    QElapsedTimer clock_;
    double elapsed_ = 0;
    cat3d::Pose pose_;
    cat3d::Pose wakeFrom_;
    bool waking_ = false;
    QPointer<QWidget> watchedWindow_;

    bool canAnimate() const {
        return isVisible() && !window()->isMinimized() && phase_==SessionPhase::Idle;
    }
    void resume() {
        if (canAnimate() && elapsed_<cat3d::sleepTime && !timer_.isActive()) {
            clock_.start();
            timer_.start();
        }
    }
    void pause() { timer_.stop(); }
    void tick() {
        if (!canAnimate()) { pause(); return; }
        elapsed_+=std::min(0.25,clock_.restart()/1000.0);
        pose_=cat3d::idlePose(elapsed_);
        if (waking_) {
            const double t=cat3d::ease(elapsed_/1.1);
            pose_.curl=wakeFrom_.curl*(1-t);
            pose_.x=wakeFrom_.x*(1-t);
            pose_.z=wakeFrom_.z*(1-t);
            pose_.yaw=cat3d::idlePose(0).yaw+
                std::remainder(wakeFrom_.yaw-cat3d::idlePose(0).yaw,2*cat3d::pi)*(1-t);
            if(t>=1) waking_=false;
        }
        if (elapsed_>=cat3d::sleepTime) pause();
        update();
    }
public:
    explicit CatBadge(QWidget* parent=nullptr) : QWidget(parent) {
        setFixedHeight(138);
        setMinimumWidth(160);
        setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        setCursor(Qt::PointingHandCursor);
        setToolTip("Click to wake CatAI");
        setAccessibleName("Animated CatAI companion");
        timer_.setInterval(83);
        connect(&timer_,&QTimer::timeout,this,[this]{tick();});
    }
    void notifyActivity() {
        if (phase_!=SessionPhase::Idle) return;
        wakeFrom_=pose_;
        waking_=true;
        elapsed_=0;
        clock_.start();
        resume();
    }
    void setPhase(SessionPhase phase) {
        if (phase==phase_) return;
        phase_=phase;
        if (phase_==SessionPhase::Idle) {
            notifyActivity();
        } else {
            pause();
            waking_=false;
            pose_=cat3d::idlePose(0);
            if (phase_==SessionPhase::Cooling) pose_.curl=1;
            update();
        }
    }
protected:
    void showEvent(QShowEvent* e) override {
        QWidget::showEvent(e);
        if (watchedWindow_!=window()) {
            if(watchedWindow_) watchedWindow_->removeEventFilter(this);
            watchedWindow_=window();
            watchedWindow_->installEventFilter(this);
        }
        resume();
    }
    void hideEvent(QHideEvent* e) override { pause(); QWidget::hideEvent(e); }
    bool eventFilter(QObject* object,QEvent* event) override {
        if(object==watchedWindow_ && event->type()==QEvent::WindowStateChange) {
            if(window()->isMinimized()) pause(); else resume();
        }
        return QWidget::eventFilter(object,event);
    }
    void mousePressEvent(QMouseEvent* e) override {
        if (e->button()==Qt::LeftButton) { notifyActivity(); e->accept(); }
        else QWidget::mousePressEvent(e);
    }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        const QRectF area=rect().adjusted(1,1,-1,-1);
        QRadialGradient glow(area.center(),area.width()*.63);
        glow.setColorAt(0,QColor("#30253f"));
        glow.setColorAt(1,QColor("#1e192c"));
        p.setPen(QColor("#3c304e"));
        p.setBrush(glow);
        p.drawRoundedRect(area,10,10);

        const double sampling=std::min({2.0,440.0/std::max(1,width()),236.0/std::max(1,height())});
        const int w=std::max(1,int(width()*sampling)), h=std::max(1,int(height()*sampling));
        auto frame=cat3d::render(w,h,pose_);
        const double scale=std::min(h/2.38,w/5.0);
        const cat3d::Vec view=cat3d::unit({3.2,2.55,5.0});
        const cat3d::Vec right=cat3d::unit(cat3d::cross({0,1,0},view));
        const cat3d::Vec up=cat3d::cross(view,right);
        const cat3d::Vec location{pose_.x,0,pose_.z};
        const double sx=(w*.5+scale*cat3d::dot(location,right))*width()/w;
        const double sy=(h*.81-scale*cat3d::dot(location,up))*height()/h;
        const double radius=scale*width()/w;
        QRadialGradient shadow(QPointF(0,0),1);
        shadow.setColorAt(0,QColor(10,7,18,155));
        shadow.setColorAt(1,QColor(10,7,18,0));
        p.save();
        p.translate(sx,sy);
        p.scale(radius*.95,radius*.27);
        p.setPen(Qt::NoPen); p.setBrush(shadow);
        p.drawEllipse(QRectF(-1,-1,2,2));
        p.restore();
        const QImage image(reinterpret_cast<const uchar*>(frame.pixels.data()),w,h,w*4,QImage::Format_ARGB32);
        p.drawImage(rect(),image);
    }
};

} // namespace catai::desktop
