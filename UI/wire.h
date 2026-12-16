#pragma once

#include "camera.h"
#include <QPainterPath>
#include <QPointF>
#include <QPainter>
#include <QColor>

namespace gui
{
    class Port;

    class Wire
    {
    public:
        Wire(Port*, Port*);

        Port *getStart() const;
        Port *getEnd() const;

        static QPainterPath createPath(const QPointF&, const QPointF&);

        QPainterPath getPath(const Camera&) const;

        void draw(QPainter&, const Camera&, const QColor&) const;

        static void drawPreview(QPainter&, const Camera&, Port*, const QPointF&);

        bool contains(const QPointF&, const Camera&, double tolerance) const;
    private:
        Port *start;
        Port *end;
    };
}
