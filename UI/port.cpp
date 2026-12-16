#include "port.h"
#include "gate.h"
#include "camera.h"
#include <QPainter>

namespace gui
{
    Port::Port(Gate* Gate, double x, double y, PortType type)
        : parentGate(Gate), offsetX(x), offsetY(y), type(type)
    {}

    double Port::getX() const
    {
        return parentGate->getX() + offsetX;
    }

    double Port::getY() const
    {
        return parentGate->getY() + offsetY;
    }

    PortType Port::getType()
    {
        return type;
    }

    bool Port::contains(double x, double y) const
    {
        double dx = x - getX();
        double dy = y - getY();

        double radius = 8.0;

        return dx * dx + dy * dy <= radius * radius;
    }

    void Port::setPortId(PortId port)
    {
        portId = port;
    }
    
    PortId Port::getPortId() const
    {
        return portId;
    }

    Gate* Port::getParentGate() const
    {
        return parentGate;
    }

    void Port::drawHover(QPainter &painter, const Camera &camera) const
    {
        double x = camera.worldToScreenX(getX());
        double y = camera.worldToScreenY(getY());

        painter.save();

        QPen pen(QColor(80, 220, 120));
        pen.setWidthF(1.5);

        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);

        double radius = 6.0;

        painter.drawEllipse(QPointF(x, y), radius, radius);

        painter.restore();
    }
}
