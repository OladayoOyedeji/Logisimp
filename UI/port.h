#pragma once

// This is the Logic port class
// I should change the name of this header
// to avoid confusion
#include "Port.h"
#include "Handles.h"

class QPainter;

namespace gui
{
    class Gate;
    class Camera;

    enum class PortType
    {
        INPUT,
        OUTPUT
    };

    class Port
    {
    public:
        Port(Gate*, double, double, PortType);

        double getX() const;
        double getY() const;

        PortType getType();

        bool contains(double, double) const;

        void setPortId(PortId);
        PortId getPortId() const;

        Gate* getParentGate() const;

        void drawHover(QPainter& painter, const Camera& camera) const;
    private:
        Gate *parentGate;

        double offsetX;
        double offsetY;

        PortType type;

        PortId portId;
    };
}
