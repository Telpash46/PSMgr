#pragma once

#include <QIcon>
#include <QPushButton>
#include <QPoint>
#include <QPropertyAnimation>

// Flat Material-style button with a short circular press ripple.
class MaterialButton : public QPushButton
{
    Q_OBJECT
    Q_PROPERTY(qreal rippleProgress READ rippleProgress WRITE setRippleProgress)

public:
    explicit MaterialButton(QWidget *parent = nullptr);

    static void setRipplesEnabled(bool enabled) { s_ripplesEnabled = enabled; }
    static bool ripplesEnabled() { return s_ripplesEnabled; }

    qreal rippleProgress() const { return m_rippleProgress; }
    void setRippleProgress(qreal value);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    void startRipple();

    QPoint m_rippleCenter;
    qreal m_rippleProgress = 0.0;
    QPropertyAnimation *m_ripple = nullptr;
    static bool s_ripplesEnabled;
};

// Toolbar button whose icon can be rotated by a QPropertyAnimation. It is
// used for the sync action so an in-flight sync is visible without relying
// only on the small status-bar dot.
class RotatingIconButton : public MaterialButton
{
    Q_OBJECT
    Q_PROPERTY(qreal iconRotation READ iconRotation WRITE setIconRotation)

public:
    explicit RotatingIconButton(QWidget *parent = nullptr);

    void setSpinnerIcon(const QIcon &icon);
    qreal iconRotation() const { return m_rotation; }
    void setIconRotation(qreal value);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QIcon m_spinnerIcon;
    qreal m_rotation = 0.0;
};
