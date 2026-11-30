#pragma once

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QColor>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QEasingCurve>
#include <QElapsedTimer>
#include <QFont>
#include <QLayout>
#include <QLayoutItem>
#include <QList>
#include <QMetaType>
#include <QMimeData>
#include <QModelIndex>
#include <QPaintEvent>
#include <QPainter>
#include <QPalette>
#include <QPushButton>
#include <QRect>
#include <QRectF>
#include <QSize>
#include <QSizePolicy>
#include <QSpacerItem>
#include <QTableWidget>
#include <QTimer>
#include <QTreeWidget>
#include <QWidgetItem>
#include <QTreeWidgetItem>

#include <functional>
#include <utility>

// Button row that keeps translated buttons usable: instead of forcing every
// button into an equal fixed share, it lays them out at their preferred width
// and wraps to another line when the card becomes too narrow.
class AdaptiveButtonRow : public QLayout
{
public:
    explicit AdaptiveButtonRow(QWidget *parent = nullptr) : QLayout(parent)
    {
        setSpacing(12);
    }

    void addItem(QLayoutItem *item) override { m_items.append({item, 0, {}}); }

    void addWidget(QWidget *widget, int stretch = 0,
                   Qt::Alignment alignment = {})
    {
        m_items.append({new QWidgetItem(widget), stretch, alignment});
    }

    void addStretch(int stretch = 0)
    {
        m_items.append({new QSpacerItem(0, 0, QSizePolicy::Expanding,
                                        QSizePolicy::Minimum),
                        stretch, {}});
    }

    int count() const override { return m_items.size(); }

    QLayoutItem *itemAt(int index) const override
    {
        if (index < 0 || index >= m_items.size()) {
            return nullptr;
        }
        return m_items.at(index).item;
    }

    QLayoutItem *takeAt(int index) override
    {
        if (index < 0 || index >= m_items.size()) {
            return nullptr;
        }
        const Entry entry = m_items.takeAt(index);
        return entry.item;
    }

    QSize minimumSize() const override
    {
        int width = 0;
        int height = 0;
        for (const Entry &entry : m_items) {
            const QSize size = entry.item->minimumSize();
            width = qMax(width, size.width());
            height = qMax(height, size.height());
        }
        return QSize(width, height) + marginsSize();
    }

    QSize sizeHint() const override
    {
        int width = m_left() + m_right();
        for (const Entry &entry : m_items) {
            width += entry.item->sizeHint().width();
        }
        if (m_items.size() > 1) {
            width += spacing() * (m_items.size() - 1);
        }
        return QSize(width, heightForWidth(width));
    }

    bool hasHeightForWidth() const override { return true; }

    int heightForWidth(int width) const override
    {
        const int available = width - m_left() - m_right();
        int lineWidth = 0;
        int lineHeight = 0;
        int height = 0;
        for (const Entry &entry : m_items) {
            const QSize hint = entry.item->sizeHint();
            if (lineWidth > 0 && lineWidth + hint.width() > available) {
                height += lineHeight + spacing();
                lineWidth = 0;
                lineHeight = 0;
            }
            lineWidth += hint.width() + spacing();
            lineHeight = qMax(lineHeight, hint.height());
        }
        if (lineHeight > 0) {
            height += lineHeight;
        }
        return height + m_top() + m_bottom();
    }

    void setGeometry(const QRect &rect) override
    {
        QLayout::setGeometry(rect);
        QRect area = rect.adjusted(m_left(), m_top(), -m_right(), -m_bottom());
        if (area.isEmpty() || m_items.isEmpty()) {
            return;
        }

        int x = area.left();
        int y = area.top();
        int rowHeight = 0;
        int rowStart = 0;
        for (int i = 0; i < m_items.size(); ++i) {
            const QSize size = m_items.at(i).item->sizeHint();
            if (i > rowStart && x + size.width() > area.right()) {
                placeRow(rowStart, i, area.left(), y, area.width(), rowHeight);
                y += rowHeight + spacing();
                x = area.left();
                rowHeight = 0;
                rowStart = i;
            }
            x += size.width() + spacing();
            rowHeight = qMax(rowHeight, size.height());
        }
        placeRow(rowStart, m_items.size(), area.left(), y, area.width(),
                 rowHeight);
    }

private:
    struct Entry {
        QLayoutItem *item;
        int stretch;
        Qt::Alignment alignment;
    };

    QList<Entry> m_items;

    QSize marginsSize() const
    {
        return QSize(m_left() + m_right(), m_top() + m_bottom());
    }

    int m_left() const { return contentsMargins().left(); }
    int m_top() const { return contentsMargins().top(); }
    int m_right() const { return contentsMargins().right(); }
    int m_bottom() const { return contentsMargins().bottom(); }

    void placeRow(int first, int last, int left, int top, int width,
                  int rowHeight)
    {
        const int count = last - first;
        if (count <= 0) {
            return;
        }

        QList<int> widths;
        int total = 0;
        for (int i = first; i < last; ++i) {
            const int preferred =
                qMax(m_items.at(i).item->sizeHint().width(),
                     m_items.at(i).item->minimumSize().width());
            widths.append(preferred);
            total += preferred;
        }

        int extra = width - total - spacing() * (count - 1);
        if (extra > 0) {
            int spacer = -1;
            for (int i = first; i < last; ++i) {
                if (m_items.at(i).item->spacerItem()) {
                    spacer = i - first;
                    break;
                }
            }
            if (spacer >= 0) {
                widths[spacer] += extra;
            } else {
                int stretchSum = 0;
                for (int i = first; i < last; ++i) {
                    stretchSum += qMax(0, m_items.at(i).stretch);
                }
                if (stretchSum == 0) {
                    const int share = extra / count;
                    for (int i = 0; i < count; ++i) {
                        widths[i] += share;
                    }
                    widths.last() += extra - share * count;
                } else {
                    int remaining = extra;
                    for (int i = first; i < last; ++i) {
                        const int stretch = qMax(0, m_items.at(i).stretch);
                        if (stretch == 0) {
                            continue;
                        }
                        const bool isLast = i == last - 1;
                        const int add = isLast ? remaining
                                               : qRound(double(extra) * stretch
                                                        / stretchSum);
                        widths[i - first] += add;
                        remaining -= add;
                    }
                }
            }
        } else if (extra < 0) {
            QList<int> shrinkable;
            int totalShrinkable = 0;
            for (int i = 0; i < count; ++i) {
                const int minimum =
                    m_items.at(first + i).item->minimumSize().width();
                const int value = qMax(0, widths.at(i) - minimum);
                shrinkable.append(value);
                totalShrinkable += value;
            }
            if (totalShrinkable > 0) {
                int remaining = -extra;
                for (int i = 0; i < count; ++i) {
                    const int value = shrinkable.at(i);
                    if (value == 0) {
                        continue;
                    }
                    const bool isLast = i == count - 1;
                    const int reduce =
                        isLast ? qMin(remaining, value)
                               : qMin(value, qRound(double(-extra) * value
                                                    / totalShrinkable));
                    widths[i] -= reduce;
                    remaining -= reduce;
                }
            }
        }

        int x = left;
        for (int i = first; i < last; ++i) {
            const Entry &entry = m_items.at(i);
            const QSize hint = entry.item->sizeHint();
            const int height = rowHeight > 0 ? rowHeight : hint.height();
            int y = top + (height - hint.height()) / 2;
            if (entry.alignment & Qt::AlignBottom) {
                y = top + height - hint.height();
            } else if (entry.alignment & Qt::AlignTop) {
                y = top;
            }
            entry.item->setGeometry(
                QRect(x, y, widths.at(i - first), hint.height()));
            x += widths.at(i - first) + spacing();
        }
    }
};

// Material 3 switch: track and thumb are drawn with QPainter so the control
// follows the custom QSS palette in both light and dark themes.
class MSwitch : public QAbstractButton
{
public:
    explicit MSwitch(QWidget *parent = nullptr, bool dark = false)
        : QAbstractButton(parent)
    {
        setCheckable(true);
        setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        setCursor(Qt::PointingHandCursor);
        applyPalette(dark);

        m_timer = new QTimer(this);
        m_timer->setInterval(16);
        connect(m_timer, &QTimer::timeout, this, [this]() { stepAnimation(); });
        connect(this, &QAbstractButton::toggled, this, [this](bool checked) {
            const qreal target = checked ? 1.0 : 0.0;
            if (!m_animationsEnabled) {
                m_timer->stop();
                setPosition(target);
                return;
            }
            m_from = m_position;
            m_to = target;
            m_elapsed.restart();
            m_timer->start();
        });
    }

    QSize sizeHint() const override { return QSize(52, 32); }
    QSize minimumSizeHint() const override { return QSize(52, 32); }

    qreal position() const { return m_position; }
    void setPosition(qreal value) { m_position = value; update(); }

    void setAnimationsEnabled(bool enabled)
    {
        m_animationsEnabled = enabled;
        if (!enabled) {
            m_timer->stop();
            setPosition(isChecked() ? 1.0 : 0.0);
        }
    }

    void setDark(bool dark) { applyPalette(dark); }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        const bool on = isChecked();
        const QColor track = on ? m_trackOn : m_trackOff;
        const QColor thumb = on ? m_thumbOn : m_thumbOff;

        const QRectF box(0, 0, width(), height());
        painter.setPen(Qt::NoPen);
        painter.setBrush(track);
        painter.drawRoundedRect(box, height() / 2.0, height() / 2.0);

        const qreal diameter = 24.0;
        const qreal travel = width() - diameter - 8.0;
        const qreal x = 4.0 + travel * m_position;
        const QRectF handle(x, (height() - diameter) / 2.0,
                            diameter, diameter);
        painter.setBrush(thumb);
        painter.drawEllipse(handle);
    }

private:
    void stepAnimation()
    {
        const qreal progress = qMin(1.0, m_elapsed.elapsed() / 160.0);
        const qreal eased = QEasingCurve(QEasingCurve::OutCubic).valueForProgress(progress);
        setPosition(m_from + (m_to - m_from) * eased);
        if (progress >= 1.0) {
            m_timer->stop();
        }
    }

    void applyPalette(bool dark)
    {
        if (dark) {
            m_trackOn = QColor(QStringLiteral("#d0bcff"));
            m_trackOff = QColor(QStringLiteral("#49454f"));
            m_thumbOn = QColor(QStringLiteral("#381e72"));
            m_thumbOff = QColor(QStringLiteral("#cac4d0"));
        } else {
            m_trackOn = QColor(QStringLiteral("#6750a4"));
            m_trackOff = QColor(QStringLiteral("#cac4d0"));
            m_thumbOn = QColor(QStringLiteral("#ffffff"));
            m_thumbOff = QColor(QStringLiteral("#ffffff"));
        }
        setPosition(isChecked() ? 1.0 : 0.0);
    }

    QTimer *m_timer = nullptr;
    QElapsedTimer m_elapsed;
    qreal m_from = 0.0;
    qreal m_to = 0.0;
    qreal m_position = 0.0;
    bool m_animationsEnabled = true;
    QColor m_trackOn;
    QColor m_trackOff;
    QColor m_thumbOn;
    QColor m_thumbOff;
};

// Narrow button with bottom-to-top text. It is shown when the groups pane is
// squeezed by the splitter, so the section stays identifiable and clickable.
class VerticalTextButton : public QPushButton
{
public:
    explicit VerticalTextButton(const QString &text, QWidget *parent = nullptr)
        : QPushButton(text, parent)
    {
        setObjectName(QStringLiteral("verticalTextButton"));
        setCursor(Qt::PointingHandCursor);
        setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
        setToolTip(text);
    }

    QSize sizeHint() const override { return QSize(36, 150); }
    QSize minimumSizeHint() const override { return QSize(28, 80); }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.fillRect(rect(), palette().color(QPalette::Window));

        painter.save();
        const QRectF bounds = rect();
        painter.translate(bounds.center());
        painter.rotate(-90);
        const QRectF textArea(-bounds.height() / 2.0, -bounds.width() / 2.0,
                              bounds.height(), bounds.width());
        QFont font = painter.font();
        font.setPixelSize(13);
        font.setWeight(QFont::Medium);
        painter.setFont(font);
        painter.setPen(palette().color(QPalette::Text));
        painter.drawText(textArea, Qt::AlignCenter, text());
        painter.restore();

        if (underMouse() || isDown()) {
            const QColor shade = palette().color(QPalette::Text);
            QColor overlay = shade;
            overlay.setAlpha(isDown() ? 36 : 20);
            painter.fillRect(rect(), overlay);
        }
    }
};

// Private MIME type carrying a vault entry id during a drag. Using our own
// format keeps the drag independent of the table's display text and lets the
// group tree accept only vault entries.
inline QString entryIdMimeType()
{
    return QStringLiteral("application/x-passvault-entry-id");
}

// Entries table that can be dragged onto a group row.
class EntryTableWidget : public QTableWidget
{
public:
    explicit EntryTableWidget(int rows = 0, int columns = 0,
                              QWidget *parent = nullptr)
        : QTableWidget(rows, columns, parent)
    {
        setDragEnabled(true);
        setDragDropMode(QAbstractItemView::DragOnly);
        setDefaultDropAction(Qt::MoveAction);
    }

protected:
    void startDrag(Qt::DropActions) override
    {
        const QModelIndex index = currentIndex();
        if (!index.isValid()) {
            return;
        }
        const QString id =
            model()->data(index.siblingAtColumn(0), Qt::UserRole).toString();
        if (id.isEmpty()) {
            return;
        }

        auto *mime = new QMimeData;
        mime->setData(entryIdMimeType(), id.toUtf8());
        mime->setText(model()->data(index.siblingAtColumn(0)).toString());
        auto *drag = new QDrag(this);
        drag->setMimeData(mime);
        drag->exec(Qt::MoveAction);
    }
};

// Group tree that accepts entry drags. The empty data role on "All entries"
// means a drop there clears the entry's group.
class GroupTreeWidget : public QTreeWidget
{
public:
    using DropHandler = std::function<void(const QString &, const QString &)>;

    explicit GroupTreeWidget(QWidget *parent = nullptr) : QTreeWidget(parent)
    {
        setAcceptDrops(true);
        setDragDropMode(QAbstractItemView::DropOnly);
        setDefaultDropAction(Qt::MoveAction);
        setDropIndicatorShown(true);
    }

    void setDropHandler(DropHandler handler)
    {
        m_dropHandler = std::move(handler);
    }

protected:
    void dragEnterEvent(QDragEnterEvent *event) override
    {
        if (event->mimeData()->hasFormat(entryIdMimeType())) {
            event->acceptProposedAction();
            return;
        }
        QTreeWidget::dragEnterEvent(event);
    }

    void dragMoveEvent(QDragMoveEvent *event) override
    {
        if (event->mimeData()->hasFormat(entryIdMimeType())) {
            event->acceptProposedAction();
            return;
        }
        QTreeWidget::dragMoveEvent(event);
    }

    void dropEvent(QDropEvent *event) override
    {
        if (!event->mimeData()->hasFormat(entryIdMimeType())) {
            QTreeWidget::dropEvent(event);
            return;
        }

        const QString id =
            QString::fromUtf8(event->mimeData()->data(entryIdMimeType()));
        QTreeWidgetItem *target = itemAt(event->position().toPoint());
        const QString group =
            target ? target->data(0, Qt::UserRole).toString() : QString();
        event->acceptProposedAction();
        if (m_dropHandler && !id.isEmpty()) {
            m_dropHandler(id, group);
        }
    }

private:
    DropHandler m_dropHandler;
};
