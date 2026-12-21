#pragma once

#include <QEvent>
#include <QPainter>
#include <QPointer>
#include <QRadialGradient>
#include <QWidget>
#include <algorithm>

namespace catai::desktop {

// Paint one circular halo behind both the mascot and the composer, not in the
// mascot's own rectangular viewport. Track the composer's layout position.
class AgentSurface final : public QWidget {
    QPointer<QWidget> target_;
    bool glowing_=false;
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.fillRect(rect(),QColor("#171220"));
        if(!glowing_ || !target_) return;
        const QPointF origin=target_->mapTo(this,QPoint(target_->width()/2,0));
        const QPointF center=origin-QPointF(0,30);
        const double radius=std::max(1.0,std::min(width()*.52,height()*.78));
        QRadialGradient glow(center,radius);
        glow.setColorAt(0,QColor(115,58,173,150));
        glow.setColorAt(.30,QColor(85,43,131,105));
        glow.setColorAt(.62,QColor(54,28,91,45));
        glow.setColorAt(1,QColor(54,28,91,0));
        p.fillRect(rect(),glow);
    }
    bool eventFilter(QObject* object,QEvent* event) override {
        if(event->type()==QEvent::Move || event->type()==QEvent::Resize || event->type()==QEvent::Show ||
           event->type()==QEvent::Hide) update();
        return QWidget::eventFilter(object,event);
    }
public:
    explicit AgentSurface(QWidget* parent=nullptr):QWidget(parent) { setObjectName("agentSurface"); }
    void setGlowTarget(QWidget* target) {
        target_=target;
        if(target) {
            target->installEventFilter(this);
            if(target->parentWidget()) target->parentWidget()->installEventFilter(this);
        }
        update();
    }
    void setGlowing(bool glowing) { glowing_=glowing; update(); }
};

} // namespace catai::desktop
