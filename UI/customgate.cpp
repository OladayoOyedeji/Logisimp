#include "customgate.h"

#include <QPainter>
#include <algorithm>

namespace gui
{
CustomGate::CustomGate(const CircuitId id,
                       const QString& name,
                       int inputs,
                       int outputs)
    : circuitName(name),
    circuitId(id)
{
    numInputs = inputs;
    numOutputs = outputs;

    width = 100.0;

    height = std::max(
        50.0,
        (std::max(inputs, outputs) + 1) * 20.0
        );

    // Create input ports.
    for (int i = 0; i < numInputs; ++i)
    {
        double portY =
            -height / 2.0 +
            height * (i + 1) / (numInputs + 1);

        inputPorts.push_back(
            new Port(this,
                     -width / 2.0,
                     portY,
                     PortType::INPUT)
            );
    }

    // Create output ports.
    for (int i = 0; i < numOutputs; ++i)
    {
        double portY =
            -height / 2.0 +
            height * (i + 1) / (numOutputs + 1);

        outputPorts.push_back(
            new Port(this,
                     width / 2.0,
                     portY,
                     PortType::OUTPUT)
            );
    }
}

void CustomGate::draw(QPainter& painter,
                      Spritesheet& sprites,
                      double screenX,
                      double screenY,
                      double zoom)
{
    double drawWidth = width * zoom;
    double drawHeight = height * zoom;

    QRectF rectangle(
        screenX - drawWidth / 2.0,
        screenY - drawHeight / 2.0,
        drawWidth,
        drawHeight
        );

    painter.save();

    painter.setPen(Qt::white);
    painter.setBrush(QColor(65, 80, 100));

    painter.drawRoundedRect(rectangle, 5, 5);

    painter.drawText(
        rectangle,
        Qt::AlignCenter,
        circuitName
        );

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(200, 200, 200));

    double radius = 4.0 * zoom;

    // Input ports.
    for (int i = 0; i < numInputs; ++i)
    {
        double portY =
            rectangle.top() +
            drawHeight * (i + 1) / (numInputs + 1);

        painter.drawEllipse(
            QPointF(rectangle.left(), portY),
            radius,
            radius
            );
    }

    // Output ports.
    for (int i = 0; i < numOutputs; ++i)
    {
        double portY =
            rectangle.top() +
            drawHeight * (i + 1) / (numOutputs + 1);

        painter.drawEllipse(
            QPointF(rectangle.right(), portY),
            radius,
            radius
            );
    }

    painter.restore();
}

bool CustomGate::contains(double worldX,
                          double worldY) const
{
    return worldX >= x - width / 2.0 &&
           worldX <= x + width / 2.0 &&
           worldY >= y - height / 2.0 &&
           worldY <= y + height / 2.0;
}
}
