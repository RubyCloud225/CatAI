#pragma once
#include "catai/InferenceSession.hpp"
#include <QWidget>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QColor>
#include <QPen>
namespace catai::desktop {
// Lightweight original mascot placeholder. It is not a 3D engine: the
// eventual independent renderer can consume exactly the same phase events.
class CatBadge final : public QWidget {
    catai::SessionPhase phase_ = catai::SessionPhase::Idle;
public:
    explicit CatBadge(QWidget* parent = nullptr) : QWidget(parent) {
        setFixedSize(86, 86);
    }
    void setPhase(catai::SessionPhase phase) {
        phase_ = phase;
        update();
    }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.scale(width() / 86.0, height() / 86.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#342b48"));
        p.drawEllipse(QRectF(5, 5, 76, 76));
        QRadialGradient fur(QPointF(32, 29), 46);
        fur.setColorAt(0, QColor("#ffe0bd"));
        fur.setColorAt(1, QColor("#ba856f"));
        p.setBrush(fur);
        if (phase_ == catai::SessionPhase::Cooling) {
            p.drawEllipse(QRectF(14, 37, 58, 31));
            QPainterPath tail;
            tail.moveTo(69, 48); tail.cubicTo(78, 70, 32, 79, 24, 61);
            p.setPen(QPen(QColor("#e8b994"), 9, Qt::SolidLine, Qt::RoundCap));
            p.drawPath(tail);
            p.setPen(Qt::NoPen); p.setBrush(QColor("#f0c7a5"));
            p.drawEllipse(QRectF(19, 33, 34, 24));
            p.setPen(QPen(QColor("#59404d"), 1.5));
            p.drawArc(QRectF(26, 42, 7, 5), 180 * 16, 180 * 16);
            p.drawArc(QRectF(38, 42, 7, 5), 180 * 16, 180 * 16);
            return;
        }
        QPainterPath ears;
        ears.moveTo(17, 34); ears.lineTo(18, 13); ears.lineTo(37, 28);
        ears.lineTo(50, 28); ears.lineTo(68, 13); ears.lineTo(69, 34); ears.closeSubpath();
        p.drawPath(ears);
        p.setBrush(QColor("#d99b9f"));
        QPainterPath inner;
        inner.moveTo(22, 29); inner.lineTo(22, 19); inner.lineTo(32, 29); inner.closeSubpath();
        inner.moveTo(55, 29); inner.lineTo(64, 19); inner.lineTo(64, 29); inner.closeSubpath();
        p.drawPath(inner);
        p.setBrush(fur);
        p.drawEllipse(QRectF(13, 25, 60, 44));
        p.setBrush(QColor("#402f3c"));
        const bool working = phase_ == catai::SessionPhase::Generating || phase_ == catai::SessionPhase::Admitting;
        p.drawEllipse(QRectF(28, 39, 5, working ? 7 : 5));
        p.drawEllipse(QRectF(53, 39, 5, working ? 7 : 5));
        p.setBrush(QColor("#edaaa7"));
        p.drawEllipse(QRectF(22, 49, 9, 4)); p.drawEllipse(QRectF(55, 49, 9, 4));
        p.setBrush(QColor("#6e4c59"));
        QPainterPath nose;
        nose.moveTo(39, 49); nose.lineTo(47, 49); nose.lineTo(43, 53); nose.closeSubpath();
        p.drawPath(nose);
        p.setPen(QPen(QColor("#6e4c59"), 1.3));
        p.drawArc(QRectF(37, 51, 7, 7), 180 * 16, 180 * 16);
        p.drawArc(QRectF(43, 51, 7, 7), 180 * 16, 180 * 16);
    }
};

} // namespace catai::desktop
