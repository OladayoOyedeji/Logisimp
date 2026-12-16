#include "wire.h"
#include "port.h"

#include <QPainterPathStroker>

namespace gui
{
    Wire::Wire(Port *startPort, Port *endPort)
        : start(startPort), end(endPort)
    {}

    Port *Wire::getStart() const
    {
        return start;
    }

    Port *Wire::getEnd() const
    {
        return end;
    }

    QPainterPath Wire::createPath(const QPointF &start, const QPointF &end)
    {
        double midX = (start.x() + end.x()) / 2.0;

        QPainterPath path;

        path.moveTo(start);
        path.lineTo(midX, start.y());
        path.lineTo(midX, end.y());
        path.lineTo(end);

        return path;
    }

    QPainterPath Wire::getPath(const Camera & camera) const
    {
        QPointF startPos = camera.worldToScreen(QPointF(start->getX(), start->getY()));

        QPointF endPos = camera.worldToScreen(QPointF(end->getX(), end->getY()));

        return createPath(startPos, endPos);
    }

    void Wire::draw(QPainter &painter, const Camera &camera, const QColor &color) const
    {
        painter.save();

        QPen pen(color);

        pen.setWidthF(2.0);

        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);

        painter.drawPath(getPath(camera));

        painter.restore();
    }

    void Wire::drawPreview(QPainter &painter, const Camera &camera, Port *start, const QPointF &mousePosition)
    {
        if (!start)
            return;

        QPointF startPos = camera.worldToScreen(
            QPointF(start->getX(), start->getY())
            );

        painter.save();

        QPen pen(QColor(128, 128, 128));

        pen.setWidthF(2.0);

        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);

        painter.drawPath(createPath(startPos, mousePosition));

        painter.restore();
    }

    bool Wire::contains(const QPointF &screenPos, const Camera &camera, double tolerance) const
    {
        QPainterPathStroker stroker;

        stroker.setWidth(tolerance * 2.0);

        QPainterPath hitbox = stroker.createStroke(getPath(camera));

        return hitbox.contains(screenPos);
    }
}
