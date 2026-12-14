#ifndef CUSTOMGATE_H
#define CUSTOMGATE_H

#include "gate.h"
#include "port.h"

namespace gui
{
    class CustomGate : public Gate
    {
    public:
        CustomGate(const CircuitId id,
                   const QString& name,
                   int inputs,
                   int outputs);

        void draw(QPainter& painter,
                  Spritesheet& sprites,
                  double screenX,
                  double screenY,
                  double zoom) override;

        bool contains(double worldX,
                      double worldY) const override;

        QString getType() const override
        {
            return "CustomGate";
        }

        CircuitId getCircuitId() const
        {
            return circuitId;
        }

        QString getCircuitName() const
        {
            return circuitName;
        }

        void setCircuitName(const QString& name)
        {
            circuitName = name;
        }

    private:
        QString circuitName;
        CircuitId circuitId;
    };
}

#endif // CUSTOMGATE_H
