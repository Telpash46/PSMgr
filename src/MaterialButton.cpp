#include "MaterialButton.h"

#include <QColor>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QEasingCurve>

bool MaterialButton::s_ripplesEnabled = true;

MaterialButton::MaterialButton(QWidget *parent)
    : QPushButton(parent)
{
    setAttribute(Qt::WA_Hover, true);
    m_ripple = new QPropertyAnimation(this, "rippleProgress", this);
    m_ripple->setDuration(280);
    m_ripple->setStartValue(0.0);
    m_ripple->setEndValue(1.0);
    m_ripple->setEasingCurve(QEasingCurve::OutQuad);
}

void MaterialButton::setRippleProgress(qreal value)
{
    m_rippleProgress = value;
    update();
}

void MaterialButton::mousePressEvent(QMouseEvent *event)
{
    const QString name = objectName();
    if (s_ripplesEnabled && event->button() == Qt::LeftButton && isEnabled()
        && name != QStringLiteral("titleButton")
        && name != QStringLiteral("closeButton")) {
        m_rippleCenter = event->position().toPoint();
        startRipple();
    }
    QPushButton::mousePressEvent(event);
}

void MaterialButton::startRipple()
{
    if (m_ripple->state() == QAbstractAnimation::Running) {
        m_ripple->stop();
    }
    m_rippleProgress = 0.0;
    m_ripple->start();
}

void MaterialButton::paintEvent(QPaintEvent *event)
{
    QPushButton::paintEvent(event);

    if (m_rippleProgress <= 0.0 || m_rippleProgress >= 1.0) {
        return;
    }

    const qreal radius = 12.0;
    QPainterPath path;
    path.addRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5),
                        radius, radius);

    QPainter painter(this);
    painter.setClipPath(path);
    painter.setPen(Qt::NoPen);

    const qreal spread = qMax(width(), height()) * 0.75;
    const int alpha = qRound(90.0 * (1.0 - m_rippleProgress));
    const QColor tint = palette().color(QPalette::Highlight);
    painter.setBrush(QColor(tint.red(), tint.green(), tint.blue(), alpha));
    painter.drawEllipse(QPointF(m_rippleCenter),
                        spread * m_rippleProgress,
                        spread * m_rippleProgress);
}

RotatingIconButton::RotatingIconButton(QWidget *parent)
    : MaterialButton(parent)
{
}

void RotatingIconButton::setSpinnerIcon(const QIcon &icon)
{
    m_spinnerIcon = icon;
    update();
}

void RotatingIconButton::setIconRotation(qreal value)
{
    if (qFuzzyCompare(value, m_rotation)) {
        return;
    }
    m_rotation = value;
    update();
}

void RotatingIconButton::paintEvent(QPaintEvent *event)
{
    MaterialButton::paintEvent(event);
    if (m_spinnerIcon.isNull()) {
        return;
    }

    const QPixmap pix = m_spinnerIcon.pixmap(iconSize());
    if (pix.isNull()) {
        return;
    }

    QPainter painter(this);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.translate(rect().center());
    if (!qFuzzyIsNull(m_rotation)) {
        painter.rotate(m_rotation);
    }
    painter.drawPixmap(QPoint(-pix.width() / 2, -pix.height() / 2), pix);
}
