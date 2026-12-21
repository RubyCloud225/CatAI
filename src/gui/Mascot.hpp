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
    enum class Action { None, Wake, Success, Failure };
    Action action_ = Action::None;
    double actionTime_ = 0, look_ = 0, lookTilt_ = 0;
    double targetLook_ = 0, targetTilt_ = 0;
    QPointer<QWidget> watchedWindow_;
    bool landing_=false, bare_=false;

    bool canAnimate() const {
        return isVisible() && !window()->isMinimized() && phase_==SessionPhase::Idle;
    }
    void resume() {
        if (canAnimate() && (elapsed_<cat3d::sleepTime || action_!=Action::None) && !timer_.isActive()) {
            clock_.start();
            timer_.start();
        }
    }
    void pause() { timer_.stop(); }
    void tick() {
        if (!canAnimate()) { pause(); return; }
        const double dt=std::min(0.25,clock_.restart()/1000.0);
        if (action_!=Action::None) {
            actionTime_+=dt;
            pose_=action_==Action::Wake ? cat3d::wakePose(wakeFrom_,actionTime_)
                : cat3d::buildPose(actionTime_,action_==Action::Success);
            if (actionTime_>= (action_==Action::Wake?2.2:1.9)) {
                action_=Action::None;
                elapsed_=0;
                pose_=cat3d::idlePose(0);
            }
        } else {
            elapsed_=std::min(cat3d::sleepTime,elapsed_+dt);
            pose_=cat3d::idlePose(elapsed_);
            // Short independent eyelid and ear movements between strolls.
            const double blink=std::fmod(elapsed_,4.7);
            pose_.blink=cat3d::pulse((blink-4.4)/.3)*(1-pose_.curl);
            pose_.earTwitch=.19*cat3d::pulse((std::fmod(elapsed_,6.4)-6.0)/.4);
        }
        look_+=(targetLook_-look_)*std::min(1.0,dt*7);
        lookTilt_+=(targetTilt_-lookTilt_)*std::min(1.0,dt*7);
        if(action_==Action::None) {
            pose_.headTurn=look_*(1-pose_.curl);
            pose_.headTilt=lookTilt_*(1-pose_.curl);
        }
        if (elapsed_>=cat3d::sleepTime && action_==Action::None) pause();
        update();
    }
public:
    explicit CatBadge(QWidget* parent=nullptr) : QWidget(parent) {
        setFixedHeight(150);
        setMouseTracking(true);
        setMinimumWidth(160);
        setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        setCursor(Qt::PointingHandCursor);
        setToolTip("Nebula · move the cursor to say hello, click to wake");
        setAccessibleName("Nebula, animated CatAI companion");
        timer_.setInterval(83);
        connect(&timer_,&QTimer::timeout,this,[this]{tick();});
    }
    void setLandingMode(bool landing,bool bare) {
        landing_=landing; bare_=bare;
        setFixedHeight(landing?220:(bare?115:150));
        update();
    }
    void notifyActivity() {
        if (phase_!=SessionPhase::Idle) return;
        if(action_==Action::None) {
            if(pose_.curl>.05 || (!landing_ && (std::abs(pose_.x)>.05 || std::abs(pose_.z)>.05 || pose_.stride>.05))) {
                wakeFrom_=pose_;
                actionTime_=0;
                action_=Action::Wake;
            }
            elapsed_=0;
        }
        resume();
    }
    void buildFinished(bool success) {
        if(phase_!=SessionPhase::Idle) return;
        action_=success?Action::Success:Action::Failure;
        actionTime_=0;
        elapsed_=0;
        resume();
    }
    void setPhase(SessionPhase phase) {
        if (phase==phase_) return;
        phase_=phase;
        if (phase_==SessionPhase::Idle) {
            notifyActivity();
        } else {
            pause();
            action_=Action::None;
            elapsed_=0;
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
    void mouseMoveEvent(QMouseEvent* e) override {
        const auto pos=e->position();
        targetLook_=std::clamp((pos.x()/std::max(1,width())-.5)*1.4,-.65,.65);
        targetTilt_=std::clamp((.5-pos.y()/std::max(1,height()))*.44,-.22,.22);
        notifyActivity();
        QWidget::mouseMoveEvent(e);
    }
    void leaveEvent(QEvent* e) override {
        targetLook_=targetTilt_=0;
        QWidget::leaveEvent(e);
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
        if(!bare_) {
            p.setPen(QColor("#3c304e"));
            p.setBrush(glow); p.drawRoundedRect(area,10,10);
        } else if(landing_) {
            QRadialGradient halo(area.center(),area.height()*1.3);
            halo.setColorAt(0,QColor(105,65,154,72)); halo.setColorAt(1,QColor(105,65,154,0));
            p.setPen(Qt::NoPen); p.setBrush(halo); p.drawRect(area);
        }

        const double sampling=std::min({2.0,440.0/std::max(1,width()),236.0/std::max(1,height())});
        const int w=std::max(1,int(width()*sampling)), h=std::max(1,int(height()*sampling));
        auto shown=pose_;
        if(landing_) {
            shown.x=shown.z=shown.stride=0;
            shown.yaw=-1.0;
            shown.perch=true;
            if(action_==Action::None && shown.stretch<.05)
                shown.sit=1;
        }
        auto frame=cat3d::render(w,h,shown);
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
        if(!bare_) {
        p.save();
        p.translate(sx,sy);
        p.scale(radius*.95,radius*.27);
        p.setPen(Qt::NoPen); p.setBrush(shadow);
        p.drawEllipse(QRectF(-1,-1,2,2));
        p.restore();
        }
        const QImage image(reinterpret_cast<const uchar*>(frame.pixels.data()),w,h,w*4,QImage::Format_ARGB32);
        p.drawImage(rect(),image);
    }
};

} // namespace catai::desktop
