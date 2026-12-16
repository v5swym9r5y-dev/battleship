#include "Icons.h"
#include <QPainterPath>
#include <QPolygonF>
#include <QtMath>

namespace {

void setStroke(QPainter& p, const QColor& c, qreal w) {
    QPen pen(c, w, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
}

void setFill(QPainter& p, const QColor& c) {
    p.setPen(Qt::NoPen);
    p.setBrush(c);
}

void drawHeartPath(QPainter& p, const QColor& c, bool filled) {
    QPainterPath path;
    path.moveTo(12.0, 20.3);
    path.cubicTo(5.1, 15.5, 2.9, 12.3, 2.9, 8.9);
    path.cubicTo(2.9, 6.1, 5.1, 4.2, 7.55, 4.2);
    path.cubicTo(9.4, 4.2, 11.05, 5.25, 12.0, 6.95);
    path.cubicTo(12.95, 5.25, 14.6, 4.2, 16.45, 4.2);
    path.cubicTo(18.9, 4.2, 21.1, 6.1, 21.1, 8.9);
    path.cubicTo(21.1, 12.3, 18.9, 15.5, 12.0, 20.3);
    if (filled) { setFill(p, c); p.drawPath(path); }
    else { setStroke(p, c, 2.0); p.drawPath(path); }
}

} // namespace

void drawIcon(QPainter& p, Icon icon, const QRectF& rect, const QColor& color) {
    if (icon == Icon::None) return;
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    const qreal s = qMin(rect.width(), rect.height()) / 24.0;
    p.translate(rect.center().x() - 12.0 * s, rect.center().y() - 12.0 * s);
    p.scale(s, s);

    switch (icon) {
    case Icon::Play: {
        QPainterPath path;
        path.moveTo(8.2, 5.4);
        path.lineTo(19.2, 12.0);
        path.lineTo(8.2, 18.6);
        path.closeSubpath();
        setFill(p, color);
        p.drawPath(path);
        break;
    }
    case Icon::Pause: {
        setFill(p, color);
        p.drawRoundedRect(QRectF(7.0, 5.2, 3.6, 13.6), 1.7, 1.7);
        p.drawRoundedRect(QRectF(13.4, 5.2, 3.6, 13.6), 1.7, 1.7);
        break;
    }
    case Icon::Prev: {
        setFill(p, color);
        p.drawRoundedRect(QRectF(6.0, 5.8, 2.4, 12.4), 1.2, 1.2);
        QPainterPath path;
        path.moveTo(18.6, 6.0);
        path.lineTo(10.2, 12.0);
        path.lineTo(18.6, 18.0);
        path.closeSubpath();
        p.drawPath(path);
        break;
    }
    case Icon::Next: {
        setFill(p, color);
        p.drawRoundedRect(QRectF(15.6, 5.8, 2.4, 12.4), 1.2, 1.2);
        QPainterPath path;
        path.moveTo(5.4, 6.0);
        path.lineTo(13.8, 12.0);
        path.lineTo(5.4, 18.0);
        path.closeSubpath();
        p.drawPath(path);
        break;
    }
    case Icon::Reload: {
        setStroke(p, color, 2.1);
        p.drawArc(QRectF(4.2, 4.2, 15.6, 15.6), 55 * 16, 285 * 16);
        // 箭头
        QPolygonF tri;
        tri << QPointF(18.9, 3.2) << QPointF(19.6, 8.4) << QPointF(14.6, 7.2);
        setFill(p, color);
        p.drawPolygon(tri);
        break;
    }
    case Icon::Heart:     drawHeartPath(p, color, false); break;
    case Icon::HeartFilled: drawHeartPath(p, color, true); break;
    case Icon::Camera: {
        setStroke(p, color, 2.0);
        QPainterPath body;
        body.moveTo(7.8, 7.4);
        body.lineTo(9.3, 4.9);
        body.lineTo(14.7, 4.9);
        body.lineTo(16.2, 7.4);
        p.drawPath(body);
        p.drawRoundedRect(QRectF(3.0, 7.4, 18.0, 12.4), 3.2, 3.2);
        p.drawEllipse(QPointF(12.0, 13.6), 3.5, 3.5);
        setFill(p, color);
        p.drawEllipse(QPointF(17.3, 10.5), 1.0, 1.0);
        break;
    }
    case Icon::Trash: {
        setStroke(p, color, 2.0);
        p.drawLine(QPointF(4.2, 7.0), QPointF(19.8, 7.0));
        QPainterPath handle;
        handle.moveTo(9.2, 7.0);
        handle.lineTo(9.2, 5.3);
        handle.quadTo(9.2, 4.4, 10.1, 4.4);
        handle.lineTo(13.9, 4.4);
        handle.quadTo(14.8, 4.4, 14.8, 5.3);
        handle.lineTo(14.8, 7.0);
        p.drawPath(handle);
        QPainterPath body;
        body.moveTo(6.2, 7.0);
        body.lineTo(7.2, 18.4);
        body.quadTo(7.4, 20.0, 9.1, 20.0);
        body.lineTo(14.9, 20.0);
        body.quadTo(16.6, 20.0, 16.8, 18.4);
        body.lineTo(17.8, 7.0);
        p.drawPath(body);
        p.setPen(QPen(color, 1.8, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(10.2, 10.4), QPointF(10.6, 16.6));
        p.drawLine(QPointF(13.8, 10.4), QPointF(13.4, 16.6));
        break;
    }
    case Icon::Copy: {
        setStroke(p, color, 2.0);
        p.drawRoundedRect(QRectF(8.8, 8.8, 11.0, 11.0), 2.6, 2.6);
        QPainterPath path;
        path.moveTo(5.6, 15.4);
        path.quadTo(4.2, 15.0, 4.2, 13.2);
        path.lineTo(4.2, 5.8);
        path.quadTo(4.2, 4.2, 5.8, 4.2);
        path.lineTo(13.2, 4.2);
        path.quadTo(15.0, 4.2, 15.4, 5.6);
        p.drawPath(path);
        break;
    }
    case Icon::Plus: {
        setStroke(p, color, 2.3);
        p.drawLine(QPointF(12, 5.2), QPointF(12, 18.8));
        p.drawLine(QPointF(5.2, 12), QPointF(18.8, 12));
        break;
    }
    case Icon::Search: {
        setStroke(p, color, 2.2);
        p.drawEllipse(QPointF(10.6, 10.6), 6.0, 6.0);
        p.drawLine(QPointF(15.2, 15.2), QPointF(19.6, 19.6));
        break;
    }
    case Icon::Clock: {
        setStroke(p, color, 2.0);
        p.drawEllipse(QPointF(12, 12), 8.4, 8.4);
        p.drawLine(QPointF(12, 7.2), QPointF(12, 12.0));
        p.drawLine(QPointF(12, 12.0), QPointF(15.6, 14.0));
        break;
    }
    case Icon::Film: {
        setStroke(p, color, 2.0);
        p.drawRoundedRect(QRectF(3.0, 4.8, 18.0, 14.4), 3.0, 3.0);
        p.drawLine(QPointF(7.8, 4.8), QPointF(7.8, 19.2));
        p.drawLine(QPointF(16.2, 4.8), QPointF(16.2, 19.2));
        p.setPen(QPen(color, 1.6, Qt::SolidLine, Qt::RoundCap));
        for (qreal x : {5.4, 18.6}) {
            p.drawPoint(QPointF(x, 8.2)); p.drawPoint(QPointF(x, 12.0)); p.drawPoint(QPointF(x, 15.8));
        }
        break;
    }
    case Icon::Folder: {
        QPainterPath path;
        path.moveTo(3.4, 7.4);
        path.quadTo(3.4, 5.6, 5.2, 5.6);
        path.lineTo(9.4, 5.6);
        path.lineTo(11.3, 8.0);
        path.lineTo(18.8, 8.0);
        path.quadTo(20.6, 8.0, 20.6, 9.8);
        path.lineTo(20.6, 17.2);
        path.quadTo(20.6, 19.0, 18.8, 19.0);
        path.lineTo(5.2, 19.0);
        path.quadTo(3.4, 19.0, 3.4, 17.2);
        path.closeSubpath();
        setFill(p, color);
        p.drawPath(path);
        break;
    }
    case Icon::Volume:
    case Icon::VolumeMute: {
        setFill(p, color);
        QPainterPath spk;
        spk.moveTo(3.6, 9.2);
        spk.lineTo(7.0, 9.2);
        spk.lineTo(11.4, 5.4);
        spk.lineTo(11.4, 18.6);
        spk.lineTo(7.0, 14.8);
        spk.lineTo(3.6, 14.8);
        spk.closeSubpath();
        p.drawPath(spk);
        setStroke(p, color, 1.9);
        if (icon == Icon::Volume) {
            p.drawArc(QRectF(11.4, 9.0, 5.6, 6.0), -55 * 16, 110 * 16);
            p.drawArc(QRectF(12.0, 6.0, 8.6, 12.0), -52 * 16, 104 * 16);
        } else {
            p.drawLine(QPointF(15.2, 9.6), QPointF(20.4, 14.8));
            p.drawLine(QPointF(20.4, 9.6), QPointF(15.2, 14.8));
        }
        break;
    }
    case Icon::Fullscreen: {
        setStroke(p, color, 2.2);
        QPainterPath path;
        path.moveTo(4.2, 9.2); path.lineTo(4.2, 5.6); path.quadTo(4.2, 4.2, 5.6, 4.2); path.lineTo(9.2, 4.2);
        path.moveTo(14.8, 4.2); path.lineTo(18.4, 4.2); path.quadTo(19.8, 4.2, 19.8, 5.6); path.lineTo(19.8, 9.2);
        path.moveTo(19.8, 14.8); path.lineTo(19.8, 18.4); path.quadTo(19.8, 19.8, 18.4, 19.8); path.lineTo(14.8, 19.8);
        path.moveTo(9.2, 19.8); path.lineTo(5.6, 19.8); path.quadTo(4.2, 19.8, 4.2, 18.4); path.lineTo(4.2, 14.8);
        p.drawPath(path);
        break;
    }
    case Icon::ExitFullscreen: {
        setStroke(p, color, 2.2);
        QPainterPath path;
        path.moveTo(9.2, 4.2); path.lineTo(9.2, 7.6); path.quadTo(9.2, 9.2, 7.6, 9.2); path.lineTo(4.2, 9.2);
        path.moveTo(19.8, 9.2); path.lineTo(16.4, 9.2); path.quadTo(14.8, 9.2, 14.8, 7.6); path.lineTo(14.8, 4.2);
        path.moveTo(14.8, 19.8); path.lineTo(14.8, 16.4); path.quadTo(14.8, 14.8, 16.4, 14.8); path.lineTo(19.8, 14.8);
        path.moveTo(4.2, 14.8); path.lineTo(7.6, 14.8); path.quadTo(9.2, 14.8, 9.2, 16.4); path.lineTo(9.2, 19.8);
        p.drawPath(path);
        break;
    }
    case Icon::Back: {
        setStroke(p, color, 2.4);
        QPainterPath path;
        path.moveTo(14.6, 5.4);
        path.lineTo(8.0, 12.0);
        path.lineTo(14.6, 18.6);
        p.drawPath(path);
        break;
    }
    case Icon::Close: {
        setStroke(p, color, 2.1);
        p.drawLine(QPointF(6.2, 6.2), QPointF(17.8, 17.8));
        p.drawLine(QPointF(17.8, 6.2), QPointF(6.2, 17.8));
        break;
    }
    case Icon::Min: {
        setStroke(p, color, 2.1);
        p.drawLine(QPointF(5.6, 12.0), QPointF(18.4, 12.0));
        break;
    }
    case Icon::Max: {
        setStroke(p, color, 1.9);
        p.drawRoundedRect(QRectF(5.6, 5.6, 12.8, 12.8), 2.2, 2.2);
        break;
    }
    case Icon::Shuffle: {
        setStroke(p, color, 2.0);
        QPainterPath p1, p2;
        p1.moveTo(3.6, 7.2); p1.lineTo(7.4, 7.2); p1.quadTo(9.8, 7.2, 11.3, 9.2); p1.lineTo(13.4, 14.8);
        p1.quadTo(14.8, 16.8, 17.2, 16.8); p1.lineTo(20.4, 16.8);
        p2.moveTo(3.6, 16.8); p2.lineTo(7.4, 16.8); p2.quadTo(9.8, 16.8, 11.3, 14.8); p2.lineTo(13.4, 9.2);
        p2.quadTo(14.8, 7.2, 17.2, 7.2); p2.lineTo(20.4, 7.2);
        p.drawPath(p1); p.drawPath(p2);
        setFill(p, color);
        QPolygonF a1; a1 << QPointF(18.0, 4.4) << QPointF(21.2, 7.2) << QPointF(18.0, 10.0);
        QPolygonF a2; a2 << QPointF(18.0, 14.0) << QPointF(21.2, 16.8) << QPointF(18.0, 19.6);
        p.drawPolygon(a1); p.drawPolygon(a2);
        break;
    }
    case Icon::Repeat:
    case Icon::RepeatOne: {
        setStroke(p, color, 2.0);
        QPainterPath path;
        path.moveTo(5.2, 10.6); path.lineTo(5.2, 7.8); path.quadTo(5.2, 5.4, 7.6, 5.4); path.lineTo(16.2, 5.4);
        path.moveTo(18.8, 13.4); path.lineTo(18.8, 16.2); path.quadTo(18.8, 18.6, 16.4, 18.6); path.lineTo(7.8, 18.6);
        p.drawPath(path);
        setFill(p, color);
        QPolygonF a1; a1 << QPointF(15.8, 2.6) << QPointF(17.2, 5.4) << QPointF(15.8, 8.2);
        QPolygonF a1b; a1b << QPointF(18.2, 2.6) << QPointF(19.6, 5.4) << QPointF(18.2, 8.2);
        QPolygonF a2; a2 << QPointF(6.2, 15.8) << QPointF(4.8, 18.6) << QPointF(6.2, 21.4);
        QPolygonF a2b; a2b << QPointF(8.2, 15.8) << QPointF(6.8, 18.6) << QPointF(8.2, 21.4);
        // 简化：两个箭头三角
        QPolygonF t1; t1 << QPointF(15.6, 2.4) << QPointF(19.4, 5.4) << QPointF(15.6, 8.4);
        QPolygonF t2; t2 << QPointF(8.4, 21.6) << QPointF(4.6, 18.6) << QPointF(8.4, 15.6);
        p.drawPolygon(t1); p.drawPolygon(t2);
        if (icon == Icon::RepeatOne) {
            QFont f("Segoe UI"); f.setPixelSize(9); f.setBold(true); f.setFamily("Bahnschrift");
            p.setFont(f);
            p.setPen(color);
            QRectF tr(8.0, 8.4, 8.0, 9.0);
            p.drawText(tr, Qt::AlignCenter, "1");
        }
        break;
    }
    case Icon::Grid: {
        setFill(p, color);
        p.drawRoundedRect(QRectF(4.0, 4.0, 7.2, 7.2), 2.2, 2.2);
        p.drawRoundedRect(QRectF(12.8, 4.0, 7.2, 7.2), 2.2, 2.2);
        p.drawRoundedRect(QRectF(4.0, 12.8, 7.2, 7.2), 2.2, 2.2);
        p.drawRoundedRect(QRectF(12.8, 12.8, 7.2, 7.2), 2.2, 2.2);
        break;
    }
    case Icon::List: {
        setFill(p, color);
        p.drawEllipse(QPointF(5.0, 6.6), 1.5, 1.5);
        p.drawEllipse(QPointF(5.0, 12.0), 1.5, 1.5);
        p.drawEllipse(QPointF(5.0, 17.4), 1.5, 1.5);
        setStroke(p, color, 2.1);
        p.drawLine(QPointF(8.8, 6.6), QPointF(19.6, 6.6));
        p.drawLine(QPointF(8.8, 12.0), QPointF(19.6, 12.0));
        p.drawLine(QPointF(8.8, 17.4), QPointF(19.6, 17.4));
        break;
    }
    case Icon::Palette: {
        setStroke(p, color, 2.0);
        QPainterPath blob;
        blob.moveTo(12.0, 3.2);
        blob.cubicTo(17.6, 3.2, 21.2, 7.0, 21.2, 11.8);
        blob.cubicTo(21.2, 15.4, 18.4, 17.2, 16.0, 17.2);
        blob.cubicTo(14.4, 17.2, 13.6, 18.0, 13.6, 19.2);
        blob.cubicTo(13.6, 20.6, 12.2, 21.4, 11.0, 21.4);
        blob.cubicTo(6.2, 21.0, 3.0, 17.0, 3.0, 12.0);
        blob.cubicTo(3.0, 7.0, 6.8, 3.2, 12.0, 3.2);
        p.drawPath(blob);
        setFill(p, color);
        p.drawEllipse(QPointF(8.4, 10.2), 1.5, 1.5);
        p.drawEllipse(QPointF(12.6, 7.6), 1.5, 1.5);
        p.drawEllipse(QPointF(16.6, 10.4), 1.5, 1.5);
        p.drawEllipse(QPointF(9.4, 15.2), 1.5, 1.5);
        break;
    }
    case Icon::More: {
        setFill(p, color);
        p.drawEllipse(QPointF(5.6, 12.0), 1.8, 1.8);
        p.drawEllipse(QPointF(12.0, 12.0), 1.8, 1.8);
        p.drawEllipse(QPointF(18.4, 12.0), 1.8, 1.8);
        break;
    }
    case Icon::Check: {
        setStroke(p, color, 2.7);
        QPainterPath path;
        path.moveTo(5.0, 12.6);
        path.lineTo(10.0, 17.4);
        path.lineTo(19.2, 7.2);
        p.drawPath(path);
        break;
    }
    case Icon::Sparkle: {
        QPainterPath path;
        path.moveTo(12.0, 2.6);
        path.quadTo(12.9, 10.4, 21.0, 12.0);
        path.quadTo(12.9, 13.6, 12.0, 21.4);
        path.quadTo(11.1, 13.6, 3.0, 12.0);
        path.quadTo(11.1, 10.4, 12.0, 2.6);
        path.closeSubpath();
        setFill(p, color);
        p.drawPath(path);
        break;
    }
    case Icon::ChevronRight: {
        setStroke(p, color, 2.3);
        QPainterPath path;
        path.moveTo(9.6, 5.6); path.lineTo(16.0, 12.0); path.lineTo(9.6, 18.4);
        p.drawPath(path);
        break;
    }
    case Icon::ChevronDown: {
        setStroke(p, color, 2.3);
        QPainterPath path;
        path.moveTo(5.8, 9.4); path.lineTo(12.0, 15.8); path.lineTo(18.2, 9.4);
        p.drawPath(path);
        break;
    }
    case Icon::Image: {
        setStroke(p, color, 2.0);
        p.drawRoundedRect(QRectF(3.0, 4.8, 18.0, 14.4), 3.0, 3.0);
        setFill(p, color);
        p.drawEllipse(QPointF(8.4, 9.6), 1.7, 1.7);
        QPainterPath m;
        m.moveTo(4.6, 17.6); m.lineTo(9.8, 12.2); m.lineTo(13.2, 15.4); m.lineTo(16.0, 12.8); m.lineTo(19.6, 17.0);
        setStroke(p, color, 1.9);
        p.drawPath(m);
        break;
    }
    case Icon::Info: {
        setStroke(p, color, 2.0);
        p.drawEllipse(QPointF(12, 12), 8.4, 8.4);
        setFill(p, color);
        p.drawEllipse(QPointF(12, 7.8), 1.3, 1.3);
        setStroke(p, color, 2.2);
        p.drawLine(QPointF(12, 11.0), QPointF(12, 16.6));
        break;
    }
    case Icon::Edit: {
        setStroke(p, color, 2.0);
        QPainterPath path;
        path.moveTo(4.4, 19.6); path.lineTo(5.2, 15.6); path.lineTo(15.4, 5.4);
        path.lineTo(18.6, 8.6); path.lineTo(8.4, 18.8); path.closeSubpath();
        p.drawPath(path);
        p.drawLine(QPointF(13.4, 7.4), QPointF(16.6, 10.6));
        break;
    }
    case Icon::Hanger: {
        setStroke(p, color, 2.0);
        p.drawArc(QRectF(9.4, 3.4, 5.6, 5.2), 20 * 16, 250 * 16);
        QPainterPath path;
        path.moveTo(12.0, 8.6); path.lineTo(12.0, 10.4);
        path.moveTo(12.0, 10.4); path.lineTo(3.8, 16.4);
        path.quadTo(2.6, 17.4, 4.2, 18.2); path.lineTo(19.8, 18.2);
        path.quadTo(21.4, 17.4, 20.2, 16.4); path.lineTo(12.0, 10.4);
        p.drawPath(path);
        break;
    }
    default: break;
    }
    p.restore();
}

QPixmap iconPixmap(Icon icon, int px, const QColor& color, qreal dpr) {
    QPixmap pm(int(px * dpr), int(px * dpr));
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    drawIcon(p, icon, QRectF(0, 0, px * dpr, px * dpr), color);
    p.end();
    pm.setDevicePixelRatio(dpr);
    return pm;
}
