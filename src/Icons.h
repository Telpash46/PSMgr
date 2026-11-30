#pragma once

#include <QColor>
#include <QCoreApplication>
#include <QDir>
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPointF>
#include <QVector>
#include <QModelIndex>
#include <QStyle>
#include <QStyledItemDelegate>
#include <QStyleOption>

// Official Material Icons (Apache-2.0), rendered from their SVG path data
// with QPainter. This keeps the theme-aware tinting without adding QtSvg.
namespace UiIcons {

enum class Kind {
    Back,
    Menu,
    More,
    Check,
    Info,
    Entries,
    Sparkle,
    Add,
    Edit,
    Delete,
    Copy,
    Generate,
    Eye,
    EyeOff,
    Sync,
    Lock,
    Settings,
    Search,
    Folder,
    Group,
    Details,
    Clock,
    Cloud,
    Palette,
    Shield,
    Key,
    Exit
};

inline QColor color(bool dark, bool accent = false)
{
    if (dark) {
        return accent ? QColor(QStringLiteral("#d0bcff"))
                      : QColor(QStringLiteral("#cac4d0"));
    }
    return accent ? QColor(QStringLiteral("#6750a4"))
                  : QColor(QStringLiteral("#49454f"));
}

inline QColor onAccent(bool dark)
{
    return dark ? QColor(QStringLiteral("#381e72"))
                : QColor(QStringLiteral("#ffffff"));
}

namespace Detail {

inline const char *pathData(Kind kind)
{
    switch (kind) {
    case Kind::Back: return R"MUI(M20 11H7.83l5.59-5.59L12 4l-8 8 8 8 1.41-1.41L7.83 13H20v-2z)MUI";
    case Kind::Menu: return R"MUI(M3 18h18v-2H3v2zm0-5h18v-2H3v2zm0-7v2h18V6H3z)MUI";
    case Kind::More: return R"MUI(M12 8c1.1 0 2-.9 2-2s-.9-2-2-2-2 .9-2 2 .9 2 2 2zm0 2c-1.1 0-2 .9-2 2s.9 2 2 2 2-.9 2-2-.9-2-2-2zm0 6c-1.1 0-2 .9-2 2s.9 2 2 2 2-.9 2-2-.9-2-2-2z)MUI";
    case Kind::Check: return R"MUI(M9 16.17L4.83 12l-1.42 1.41L9 19 21 7l-1.41-1.41z)MUI";
    case Kind::Info: return R"MUI(M12 2C6.48 2 2 6.48 2 12s4.48 10 10 10 10-4.48 10-10S17.52 2 12 2zm1 15h-2v-6h2v6zm0-8h-2V7h2v2z)MUI";
    case Kind::Entries: return R"MUI(M4 10.5c-.83 0-1.5.67-1.5 1.5s.67 1.5 1.5 1.5 1.5-.67 1.5-1.5-.67-1.5-1.5-1.5zm0-6c-.83 0-1.5.67-1.5 1.5S3.17 7.5 4 7.5 5.5 6.83 5.5 6 4.83 4.5 4 4.5zm0 12c-.83 0-1.5.68-1.5 1.5s.68 1.5 1.5 1.5 1.5-.68 1.5-1.5-.67-1.5-1.5-1.5zM7 19h14v-2H7v2zm0-6h14v-2H7v2zm0-8v2h14V5H7z)MUI";
    case Kind::Sparkle: return R"MUI(M19 9l1.25-2.75L23 5l-2.75-1.25L19 1l-1.25 2.75L15 5l2.75 1.25L19 9zm-7.5.5L9 4 6.5 9.5 1 12l5.5 2.5L9 20l2.5-5.5L17 12l-5.5-2.5zM19 15l-1.25 2.75L15 19l2.75 1.25L19 23l1.25-2.75L23 19l-2.75-1.25L19 15z)MUI";
    case Kind::Add: return R"MUI(M19 13h-6v6h-2v-6H5v-2h6V5h2v6h6v2z)MUI";
    case Kind::Edit: return R"MUI(M3 17.25V21h3.75L17.81 9.94l-3.75-3.75L3 17.25zM20.71 7.04c.39-.39.39-1.02 0-1.41l-2.34-2.34c-.39-.39-1.02-.39-1.41 0l-1.83 1.83 3.75 3.75 1.83-1.83z)MUI";
    case Kind::Delete: return R"MUI(M6 19c0 1.1.9 2 2 2h8c1.1 0 2-.9 2-2V7H6v12zM19 4h-3.5l-1-1h-5l-1 1H5v2h14V4z)MUI";
    case Kind::Copy: return R"MUI(M16 1H4c-1.1 0-2 .9-2 2v14h2V3h12V1zm3 4H8c-1.1 0-2 .9-2 2v14c0 1.1.9 2 2 2h11c1.1 0 2-.9 2-2V7c0-1.1-.9-2-2-2zm0 16H8V7h11v14z)MUI";
    case Kind::Generate: return R"MUI(M2,17h20v2H2V17z M3.15,12.95L4,11.47l0.85,1.48l1.3-0.75L5.3,10.72H7v-1.5H5.3l0.85-1.47L4.85,7L4,8.47L3.15,7l-1.3,0.75 L2.7,9.22H1v1.5h1.7L1.85,12.2L3.15,12.95z M9.85,12.2l1.3,0.75L12,11.47l0.85,1.48l1.3-0.75l-0.85-1.48H15v-1.5h-1.7l0.85-1.47 L12.85,7L12,8.47L11.15,7l-1.3,0.75l0.85,1.47H9v1.5h1.7L9.85,12.2z M23,9.22h-1.7l0.85-1.47L20.85,7L20,8.47L19.15,7l-1.3,0.75 l0.85,1.47H17v1.5h1.7l-0.85,1.48l1.3,0.75L20,11.47l0.85,1.48l1.3-0.75l-0.85-1.48H23V9.22z)MUI";
    case Kind::Eye: return R"MUI(M12 4.5C7 4.5 2.73 7.61 1 12c1.73 4.39 6 7.5 11 7.5s9.27-3.11 11-7.5c-1.73-4.39-6-7.5-11-7.5zM12 17c-2.76 0-5-2.24-5-5s2.24-5 5-5 5 2.24 5 5-2.24 5-5 5zm0-8c-1.66 0-3 1.34-3 3s1.34 3 3 3 3-1.34 3-3-1.34-3-3-3z)MUI";
    case Kind::EyeOff: return R"MUI(M12 7c2.76 0 5 2.24 5 5 0 .65-.13 1.26-.36 1.83l2.92 2.92c1.51-1.26 2.7-2.89 3.43-4.75-1.73-4.39-6-7.5-11-7.5-1.4 0-2.74.25-3.98.7l2.16 2.16C10.74 7.13 11.35 7 12 7zM2 4.27l2.28 2.28.46.46C3.08 8.3 1.78 10.02 1 12c1.73 4.39 6 7.5 11 7.5 1.55 0 3.03-.3 4.38-.84l.42.42L19.73 22 21 20.73 3.27 3 2 4.27zM7.53 9.8l1.55 1.55c-.05.21-.08.43-.08.65 0 1.66 1.34 3 3 3 .22 0 .44-.03.65-.08l1.55 1.55c-.67.33-1.41.53-2.2.53-2.76 0-5-2.24-5-5 0-.79.2-1.53.53-2.2zm4.31-.78l3.15 3.15.02-.16c0-1.66-1.34-3-3-3l-.17.01z)MUI";
    case Kind::Sync: return R"MUI(M12 6v3l4-4-4-4v3c-4.42 0-8 3.58-8 8 0 1.57.46 3.03 1.24 4.26L6.7 14.8c-.45-.83-.7-1.79-.7-2.8 0-3.31 2.69-6 6-6zm6.76 1.74L17.3 9.2c.44.84.7 1.79.7 2.8 0 3.31-2.69 6-6 6v-3l-4 4 4 4v-3c4.42 0 8-3.58 8-8 0-1.57-.46-3.03-1.24-4.26z)MUI";
    case Kind::Lock: return R"MUI(M18 8h-1V6c0-2.76-2.24-5-5-5S7 3.24 7 6v2H6c-1.1 0-2 .9-2 2v10c0 1.1.9 2 2 2h12c1.1 0 2-.9 2-2V10c0-1.1-.9-2-2-2zm-6 9c-1.1 0-2-.9-2-2s.9-2 2-2 2 .9 2 2-.9 2-2 2zm3.1-9H8.9V6c0-1.71 1.39-3.1 3.1-3.1 1.71 0 3.1 1.39 3.1 3.1v2z)MUI";
    case Kind::Settings: return R"MUI(M19.14,12.94c0.04-0.3,0.06-0.61,0.06-0.94c0-0.32-0.02-0.64-0.07-0.94l2.03-1.58c0.18-0.14,0.23-0.41,0.12-0.61 l-1.92-3.32c-0.12-0.22-0.37-0.29-0.59-0.22l-2.39,0.96c-0.5-0.38-1.03-0.7-1.62-0.94L14.4,2.81c-0.04-0.24-0.24-0.41-0.48-0.41 h-3.84c-0.24,0-0.43,0.17-0.47,0.41L9.25,5.35C8.66,5.59,8.12,5.92,7.63,6.29L5.24,5.33c-0.22-0.08-0.47,0-0.59,0.22L2.74,8.87 C2.62,9.08,2.66,9.34,2.86,9.48l2.03,1.58C4.84,11.36,4.8,11.69,4.8,12s0.02,0.64,0.07,0.94l-2.03,1.58 c-0.18,0.14-0.23,0.41-0.12,0.61l1.92,3.32c0.12,0.22,0.37,0.29,0.59,0.22l2.39-0.96c0.5,0.38,1.03,0.7,1.62,0.94l0.36,2.54 c0.05,0.24,0.24,0.41,0.48,0.41h3.84c0.24,0,0.44-0.17,0.47-0.41l0.36-2.54c0.59-0.24,1.13-0.56,1.62-0.94l2.39,0.96 c0.22,0.08,0.47,0,0.59-0.22l1.92-3.32c0.12-0.22,0.07-0.47-0.12-0.61L19.14,12.94z M12,15.6c-1.98,0-3.6-1.62-3.6-3.6 s1.62-3.6,3.6-3.6s3.6,1.62,3.6,3.6S13.98,15.6,12,15.6z)MUI";
    case Kind::Search: return R"MUI(M15.5 14h-.79l-.28-.27C15.41 12.59 16 11.11 16 9.5 16 5.91 13.09 3 9.5 3S3 5.91 3 9.5 5.91 16 9.5 16c1.61 0 3.09-.59 4.23-1.57l.27.28v.79l5 4.99L20.49 19l-4.99-5zm-6 0C7.01 14 5 11.99 5 9.5S7.01 5 9.5 5 14 7.01 14 9.5 11.99 14 9.5 14z)MUI";
    case Kind::Folder: return R"MUI(M10 4H4c-1.1 0-1.99.9-1.99 2L2 18c0 1.1.9 2 2 2h16c1.1 0 2-.9 2-2V8c0-1.1-.9-2-2-2h-8l-2-2z)MUI";
    case Kind::Group: return R"MUI(M12,12.75c1.63,0,3.07,0.39,4.24,0.9c1.08,0.48,1.76,1.56,1.76,2.73L18,18H6l0-1.61c0-1.18,0.68-2.26,1.76-2.73 C8.93,13.14,10.37,12.75,12,12.75z M4,13c1.1,0,2-0.9,2-2c0-1.1-0.9-2-2-2s-2,0.9-2,2C2,12.1,2.9,13,4,13z M5.13,14.1 C4.76,14.04,4.39,14,4,14c-0.99,0-1.93,0.21-2.78,0.58C0.48,14.9,0,15.62,0,16.43V18l4.5,0v-1.61C4.5,15.56,4.73,14.78,5.13,14.1z M20,13c1.1,0,2-0.9,2-2c0-1.1-0.9-2-2-2s-2,0.9-2,2C18,12.1,18.9,13,20,13z M24,16.43c0-0.81-0.48-1.53-1.22-1.85 C21.93,14.21,20.99,14,20,14c-0.39,0-0.76,0.04-1.13,0.1c0.4,0.68,0.63,1.46,0.63,2.29V18l4.5,0V16.43z M12,6c1.66,0,3,1.34,3,3 c0,1.66-1.34,3-3,3s-3-1.34-3-3C9,7.34,10.34,6,12,6z)MUI";
    case Kind::Details: return R"MUI(M14 2H6c-1.1 0-1.99.9-1.99 2L4 20c0 1.1.89 2 1.99 2H18c1.1 0 2-.9 2-2V8l-6-6zm2 16H8v-2h8v2zm0-4H8v-2h8v2zm-3-5V3.5L18.5 9H13z)MUI";
    case Kind::Clock: return R"MUI(M11.99 2C6.47 2 2 6.48 2 12s4.47 10 9.99 10C17.52 22 22 17.52 22 12S17.52 2 11.99 2zM12 20c-4.42 0-8-3.58-8-8s3.58-8 8-8 8 3.58 8 8-3.58 8-8 8z M12.5 7H11v6l5.25 3.15.75-1.23-4.5-2.67z)MUI";
    case Kind::Cloud: return R"MUI(M19.35 10.04C18.67 6.59 15.64 4 12 4 9.11 4 6.6 5.64 5.35 8.04 2.34 8.36 0 10.91 0 14c0 3.31 2.69 6 6 6h13c2.76 0 5-2.24 5-5 0-2.64-2.05-4.78-4.65-4.96z)MUI";
    case Kind::Palette: return R"MUI(M12,2C6.49,2,2,6.49,2,12s4.49,10,10,10c1.38,0,2.5-1.12,2.5-2.5c0-0.61-0.23-1.2-0.64-1.67c-0.08-0.1-0.13-0.21-0.13-0.33 c0-0.28,0.22-0.5,0.5-0.5H16c3.31,0,6-2.69,6-6C22,6.04,17.51,2,12,2z M17.5,13c-0.83,0-1.5-0.67-1.5-1.5c0-0.83,0.67-1.5,1.5-1.5 s1.5,0.67,1.5,1.5C19,12.33,18.33,13,17.5,13z M14.5,9C13.67,9,13,8.33,13,7.5C13,6.67,13.67,6,14.5,6S16,6.67,16,7.5 C16,8.33,15.33,9,14.5,9z M5,11.5C5,10.67,5.67,10,6.5,10S8,10.67,8,11.5C8,12.33,7.33,13,6.5,13S5,12.33,5,11.5z M11,7.5 C11,8.33,10.33,9,9.5,9S8,8.33,8,7.5C8,6.67,8.67,6,9.5,6S11,6.67,11,7.5z)MUI";
    case Kind::Shield: return R"MUI(M12 1L3 5v6c0 5.55 3.84 10.74 9 12 5.16-1.26 9-6.45 9-12V5l-9-4z)MUI";
    case Kind::Key: return R"MUI(M21,10h-8.35C11.83,7.67,9.61,6,7,6c-3.31,0-6,2.69-6,6s2.69,6,6,6c2.61,0,4.83-1.67,5.65-4H13l2,2l2-2l2,2l4-4.04L21,10z M7,15c-1.65,0-3-1.35-3-3c0-1.65,1.35-3,3-3s3,1.35,3,3C10,13.65,8.65,15,7,15z)MUI";
    case Kind::Exit: return R"MUI(M17 7l-1.41 1.41L18.17 11H8v2h10.17l-2.58 2.58L17 17l5-5zM4 5h8V3H4c-1.1 0-2 .9-2 2v14c0 1.1.9 2 2 2h8v-2H4V5z)MUI";
    }
    return "";
}

inline QPainterPath parseSvgPath(const char *text)
{
    QPainterPath result;
    const QByteArray data(text);
    const int size = data.size();
    int i = 0;

    auto skipSpace = [&]() {
        while (i < size) {
            const char c = data.at(i);
            if (c == ' ' || c == ',' || c == '\t' || c == '\n' || c == '\r') {
                ++i;
            } else {
                break;
            }
        }
    };

    auto number = [&]() -> qreal {
        skipSpace();
        const int start = i;
        if (i < size && (data.at(i) == '+' || data.at(i) == '-')) {
            ++i;
        }
        bool digits = false;
        bool dot = false;
        while (i < size) {
            const char c = data.at(i);
            if (c >= '0' && c <= '9') {
                digits = true;
                ++i;
            } else if (c == '.' && !dot) {
                dot = true;
                ++i;
            } else if (c == 'e' || c == 'E') {
                ++i;
                if (i < size && (data.at(i) == '+' || data.at(i) == '-')) {
                    ++i;
                }
                while (i < size && data.at(i) >= '0' && data.at(i) <= '9') {
                    digits = true;
                    ++i;
                }
                break;
            } else {
                break;
            }
        }
        return digits ? QByteArray(data.constData() + start, i - start).toDouble()
                      : 0.0;
    };

    QPointF current;
    QPointF subpathStart;
    QPointF cubicControl;
    bool hasCubicControl = false;
    char command = 0;

    while (i < size) {
        skipSpace();
        if (i >= size) {
            break;
        }
        const char c = data.at(i);
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) {
            command = c;
            ++i;
        }
        if (command == 0) {
            break;
        }
        const bool relative = command >= 'a' && command <= 'z';
        const char upper = relative ? static_cast<char>(command - 'a' + 'A')
                                    : command;

        switch (upper) {
        case 'M': {
            const qreal pointX = number();
            const qreal pointY = number();
            QPointF point(pointX, pointY);
            if (relative) {
                point += current;
            }
            result.moveTo(point);
            current = point;
            subpathStart = point;
            hasCubicControl = false;
            command = relative ? 'l' : 'L';
            break;
        }
        case 'L': {
            const qreal pointX = number();
            const qreal pointY = number();
            QPointF point(pointX, pointY);
            if (relative) {
                point += current;
            }
            result.lineTo(point);
            current = point;
            hasCubicControl = false;
            break;
        }
        case 'H': {
            qreal x = number();
            if (relative) {
                x += current.x();
            }
            current.setX(x);
            result.lineTo(current);
            hasCubicControl = false;
            break;
        }
        case 'V': {
            qreal y = number();
            if (relative) {
                y += current.y();
            }
            current.setY(y);
            result.lineTo(current);
            hasCubicControl = false;
            break;
        }
        case 'C': {
            const qreal control1X = number();
            const qreal control1Y = number();
            const qreal control2X = number();
            const qreal control2Y = number();
            QPointF control1(control1X, control1Y);
            QPointF control2(control2X, control2Y);
            const qreal pointX = number();
            const qreal pointY = number();
            QPointF point(pointX, pointY);
            if (relative) {
                control1 += current;
                control2 += current;
                point += current;
            }
            result.cubicTo(control1, control2, point);
            cubicControl = control2;
            hasCubicControl = true;
            current = point;
            break;
        }
        case 'S': {
            const qreal control2X = number();
            const qreal control2Y = number();
            QPointF control2(control2X, control2Y);
            const qreal pointX = number();
            const qreal pointY = number();
            QPointF point(pointX, pointY);
            if (relative) {
                control2 += current;
                point += current;
            }
            const QPointF control1 = hasCubicControl
                                         ? current * 2 - cubicControl
                                         : current;
            result.cubicTo(control1, control2, point);
            cubicControl = control2;
            hasCubicControl = true;
            current = point;
            break;
        }
        case 'Z':
            result.closeSubpath();
            current = subpathStart;
            hasCubicControl = false;
            break;
        default:
            break;
        }
    }

    return result;
}

inline const QPainterPath &materialPath(Kind kind)
{
    static QVector<QPainterPath> cache(static_cast<int>(Kind::Exit) + 1);
    const int index = static_cast<int>(kind);
    if (index >= 0 && index < cache.size() && cache[index].isEmpty()) {
        cache[index] = parseSvgPath(pathData(kind));
    }
    return cache[index];
}

} // namespace Detail

inline QPixmap pixmap(Kind kind, const QColor &tint, int size)
{
    QPixmap image(size, size);
    image.fill(Qt::transparent);

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.scale(static_cast<qreal>(size) / 24.0,
                  static_cast<qreal>(size) / 24.0);
    painter.setPen(Qt::NoPen);
    painter.setBrush(tint);
    QPainterPath path = Detail::materialPath(kind);
    path.setFillRule(Qt::WindingFill);
    painter.drawPath(path);
    return image;
}

inline QIcon icon(Kind kind, const QColor &tint)
{
    QIcon result;
    result.addPixmap(pixmap(kind, tint, 32));
    result.addPixmap(pixmap(kind, tint, 48));
    return result;
}

} // namespace UiIcons

// Branded PSMgr logo. The PNG lives next to the translations in resources/ and
// is reused for the window/taskbar icon, headers and welcome card badges.
namespace AppLogo {

inline QString filePath()
{
    return QDir(QCoreApplication::applicationDirPath())
        .filePath(QStringLiteral("resources/logo.png"));
}

inline QPixmap pixmap(int size)
{
    static QPixmap source;
    if (source.isNull()) {
        source.load(filePath());
    }
    if (source.isNull()) {
        return UiIcons::pixmap(UiIcons::Kind::Shield,
                               UiIcons::color(false, true), size);
    }
    return source.scaled(size, size, Qt::KeepAspectRatio,
                         Qt::SmoothTransformation);
}

inline QIcon icon()
{
    QIcon result;
    const int sizes[] = {16, 24, 32, 48, 64, 128, 256};
    for (int size : sizes) {
        result.addPixmap(pixmap(size));
    }
    return result;
}

} // namespace AppLogo

// Qt draws a dashed focus rectangle around the current cell by default. The
// small outline looks like a border around one part of a selected row, so it
// is intentionally suppressed while the row highlight stays intact.
class NoFocusRectDelegate : public QStyledItemDelegate
{
public:
    explicit NoFocusRectDelegate(QObject *parent = nullptr)
        : QStyledItemDelegate(parent) {}

protected:
    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override
    {
        QStyleOptionViewItem adjusted(option);
        adjusted.state &= ~QStyle::State_HasFocus;
        QStyledItemDelegate::paint(painter, adjusted, index);
    }
};