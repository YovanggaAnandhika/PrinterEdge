#pragma once

#include <QColor>
#include <QIcon>
#include <QPainter>
#include <QPixmap>

namespace printedge::ui::theme {

enum class IconKind {
    Scan,
    Printer,
    Config,
    Refresh,
    Connect,
    Usb,
    Detach,
    Network,
    TestPrint,
    Save,
    Key,
    Disconnect,
    Plus,
    Logout,
    Back
};

inline QIcon makeIcon(IconKind kind, const QColor& color = QColor(QStringLiteral("#475569"))) {
    QPixmap pm(32, 32);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(color, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);

    switch (kind) {
    case IconKind::Scan:
        p.drawEllipse(QPointF(16, 16), 3.0, 3.0);
        p.drawArc(7, 7, 18, 18, 30 * 16, 120 * 16);
        p.drawArc(7, 7, 18, 18, 210 * 16, 120 * 16);
        p.drawArc(3, 3, 26, 26, 40 * 16, 100 * 16);
        p.drawArc(3, 3, 26, 26, 220 * 16, 100 * 16);
        break;
    case IconKind::Printer:
    case IconKind::TestPrint:
        p.drawRoundedRect(7, 11, 18, 10, 2, 2);
        p.drawRect(10, 5, 12, 6);
        p.drawRect(10, 17, 12, 9);
        break;
    case IconKind::Config:
        p.drawLine(6, 9, 26, 9);
        p.drawLine(6, 16, 26, 16);
        p.drawLine(6, 23, 26, 23);
        p.setBrush(color);
        p.drawEllipse(QPointF(12, 9), 2.5, 2.5);
        p.drawEllipse(QPointF(21, 16), 2.5, 2.5);
        p.drawEllipse(QPointF(14, 23), 2.5, 2.5);
        break;
    case IconKind::Refresh:
        p.drawArc(7, 7, 18, 18, 30 * 16, 280 * 16);
        p.drawLine(23, 7, 25, 12);
        p.drawLine(23, 7, 18, 9);
        break;
    case IconKind::Connect:
        p.drawLine(7, 16, 23, 16);
        p.drawLine(17, 10, 24, 16);
        p.drawLine(17, 22, 24, 16);
        break;
    case IconKind::Usb:
        p.drawLine(16, 25, 16, 7);
        p.drawLine(16, 7, 13, 10);
        p.drawLine(16, 7, 19, 10);
        p.drawLine(16, 19, 10, 14);
        p.drawLine(16, 16, 22, 12);
        p.setBrush(color);
        p.drawEllipse(QPointF(16, 25), 2.2, 2.2);
        break;
    case IconKind::Detach:
    case IconKind::Disconnect:
        p.drawLine(9, 9, 23, 23);
        p.drawLine(23, 9, 9, 23);
        break;
    case IconKind::Network:
        p.drawEllipse(QPointF(16, 16), 9.0, 9.0);
        p.drawEllipse(QPointF(16, 16), 4.0, 9.0);
        p.drawLine(7, 16, 25, 16);
        break;
    case IconKind::Save:
        p.drawLine(7, 17, 13, 23);
        p.drawLine(13, 23, 25, 9);
        break;
    case IconKind::Key:
        p.drawEllipse(QPointF(11, 16), 4.5, 4.5);
        p.drawLine(15, 16, 26, 16);
        p.drawLine(22, 16, 22, 20);
        p.drawLine(25, 16, 25, 20);
        break;
    case IconKind::Plus:
        p.drawLine(16, 8, 16, 24);
        p.drawLine(8, 16, 24, 16);
        break;
    case IconKind::Logout:
        p.drawLine(14, 7, 8, 7);
        p.drawLine(8, 7, 8, 25);
        p.drawLine(8, 25, 14, 25);
        p.drawLine(14, 16, 25, 16);
        p.drawLine(20, 11, 25, 16);
        p.drawLine(20, 21, 25, 16);
        break;
    case IconKind::Back:
        p.drawLine(24, 16, 8, 16);
        p.drawLine(14, 10, 8, 16);
        p.drawLine(14, 22, 8, 16);
        break;
    }
    return QIcon(pm);
}

} // namespace printedge::ui::theme
