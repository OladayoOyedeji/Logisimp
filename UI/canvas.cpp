#include "canvas.h"
#include "wire.h"
#include "gates.h" //GUI Gates class
#include "Gates.h" //Logic Gates class
                   //Probably should change these names

#include "camera.h"
#include "customgate.h"

#include <iostream>
#include <QHash>
#include <QSet>
#include <algorithm>
#include <iterator>
#include <QMessageBox>
#include <exception>

namespace gui
{
    Canvas::Canvas(ProjectController& controller,
               CircuitLayout& layout,
               CircuitId circuitId,
               QWidget* parent)
        : CanvasBase(parent),
          spriteSheet("resources/Logisimp-spritesheet.png"),
          projectController(controller),
          circuitLayout(layout)
    {
        setFocusPolicy(Qt::StrongFocus);
        setMouseTracking(true);

        // Open an Editor for logical circuit
        editorController = std::make_unique<EditorController>(
            projectController,
            circuitId,
            circuitLayout
            );

        RuntimePath instance =
            projectController.start_instance(circuitId);

        editorController->bind_instance(instance);

        cameraTimer.setInterval(16);

        connect(&cameraTimer, &QTimer::timeout,
                this, &Canvas::updateCamera);
        cameraTimer.start();
    }

    Canvas::~Canvas()
    {
        for (Wire* wire : wires)
        {
            delete wire;
        }

        wires.clear();

        for (Gate* gate : gates)
        {
            delete gate;
        }

        gates.clear();
    }

    double Canvas::snapToGrid(double value)
    {
        return std::round(value/gridsize) * gridsize;
    }

    void Canvas::updateCamera()
    {
        if (!isVisible())
            return;
        camera.updateMovement(wPressed, sPressed, aPressed, dPressed, 5.0);
        update();
    }

    void Canvas::placeGate(Gate *newGate, ComponentId componentId,
                           double worldX, double worldY)
    {
        mousePosition = mapFromGlobal(QCursor::pos());
        newGate->setPosition(worldX, worldY);
        newGate->setComponentId(componentId);

        bindPorts(newGate, componentId);
        
        gates.push_back(newGate);

        update();
    }
    
    void Canvas::deleteSelectedGate()
    {
        if(selectedGate == NULL)
            return;

        Gate *gateToDelete = selectedGate;
        ComponentId id = gateToDelete->getComponentId();

        try
        {
            editorController->delete_component(id);
        }
        catch (const std::exception& e)
        {
            std::cerr << "Unable to delete component: "
                      << e.what() << '\n';
            return;
        }

        // Cancel unfinished wires
        if(wireStart != NULL &&
           wireStart->getParentGate() == gateToDelete)
        {
            wireStart =  NULL;
            drawingWire = false;
        }

        // Delete all gates attached to deleted gate
        for(auto it = wires.begin(); it != wires.end();)
        {
            Wire *wire = *it;

            bool connected =
                wire->getStart()->getParentGate() == gateToDelete ||
                wire->getEnd()->getParentGate() == gateToDelete;

            if(connected)
            {
                delete wire;
                it = wires.erase(it);
            }
            else
                ++it;
        }

        //Remove gate from the graphical gate vector
        auto it = std::find(
            gates.begin(),
            gates.end(),
            gateToDelete);

        if(it != gates.end())
            gates.erase(it);

        selectedGate = NULL;
        draggingGate = false;

        delete gateToDelete;

        refreshSimulation();
    }

    Wire* Canvas::findWire(const QPointF &screenPos) const
    {
        const double tolerance = 8.0;
        const double toleranceSquared = tolerance * tolerance;

        for(auto it = wires.rbegin(); it != wires.rend(); ++it)
        {
            Wire* wire = *it;

            Port* start = wire->getStart();
            Port* end = wire->getEnd();

            QPointF a = camera.worldToScreen(QPointF(start->getX(), start->getY()));
            QPointF b = camera.worldToScreen(QPointF(end->getX(), end->getY()));

            double dx = b.x() - a.x();
            double dy = b.y() - a.y();

            double lengthSquared = dx * dx + dy * dy;

            double t = 0.0;

            if (lengthSquared > 0.0)
            {
                t = ((screenPos.x() - a.x()) * dx + (screenPos.y() - a.y()) * dy) / lengthSquared;

                t = std::clamp(t, 0.0, 1.0);
            }

            double closestX = a.x() + t * dx;
            double closestY = a.y() + t * dy;

            double distanceX = screenPos.x() - closestX;
            double distanceY = screenPos.y() - closestY;

            double distanceSquared =
                distanceX * distanceX + distanceY * distanceY;

            if (distanceSquared <= toleranceSquared)
                return wire;
        }

        return NULL;
    }

    void Canvas::deleteWire(Wire* wire)
    {
        if(wire == NULL)
            return;

        PortId inputID = wire->getEnd()->getPortId();

        editorController->disconnect_port(inputID);

        auto it = std::find(wires.begin(), wires.end(), wire);

        if (it != wires.end())
        {
            delete *it;
            wires.erase(it);
        }

        refreshSimulation();
    }

    Port *Canvas::findport(double worldX, double worldY)
    {
        for(Gate *gate : gates)
        {
            for(Port *port : gate->getInputPorts())
            {
                if(port->contains(worldX, worldY))
                    return port;
            }

            for(Port *port : gate->getOutputPorts())
            {
                if(port->contains(worldX, worldY))
                    return port;
            }
        }

        return NULL;
    }

    void Canvas::bindPorts(Gate* visualGate, ComponentId componentId)
    {
        const auto& visualInputs = visualGate->getInputPorts();
        const auto& visualOutputs = visualGate->getOutputPorts();

        std::vector<PortId> logicalInputs =
            editorController->inputs(componentId);
        std::vector<PortId> logicalOutputs =
            editorController->outputs(componentId);

        // Verify Port Counts Match
        if (visualInputs.size() != logicalInputs.size() ||
            visualOutputs.size() != logicalOutputs.size())
        {
            throw std::runtime_error("Port count mismatch");
        }

        for (size_t i = 0; i < visualInputs.size(); ++i)
        {
            visualInputs[i]->setPortId(logicalInputs[i]);
        }

        for (size_t i = 0; i < visualOutputs.size(); ++i)
        {
            visualOutputs[i]->setPortId(logicalOutputs[i]);
        }
    }

    bool Canvas::validConnection(Port* output, Port* input) const
    {
        // Both ports must exist.
        if (!output || !input)
            return false;

        // Require output-to-input connections.
        if (output->getType() != PortType::OUTPUT ||
            input->getType() != PortType::INPUT)
            return false;
        
        PortId outputId = output->getPortId();
        PortId inputId = input->getPortId();

        // Check for unassigned IDs.
        if (outputId.value < 0 || outputId.generation < 0 ||
            inputId.value < 0 || inputId.generation < 0)
            return false;

        // Reject connecting a gate to itself.
        if (output->getParentGate() == input->getParentGate())
            return false;

        // Prevent duplicate graphical wires.
        for (Wire* wire : wires)
        {
            if (wire->getStart() == output &&
                wire->getEnd() == input)
            {
                return false;
            }
        }

        // Prevent two outputs in one input
        if(inputOccupied(input))
            return false;

        return true;
    }

    bool Canvas::inputOccupied(Port* input) const
    {
        if(input == NULL)
            return false;

        for(Wire* wire : wires)
        {
            if(wire->getEnd() == input)
                return true;
        }
        return false;
    }

    void Canvas::refreshSimulation()
    {
        try
        {
            if (!editorController->run_simulation())
                std::cerr << "Simulation did not converge\n";

            update();
        }
        catch (const std::exception& e)
        {
            std::cerr << "Simulation failed: "
                      << e.what() << '\n';
        }
    }

    QJsonObject Canvas::serialize() const
    {
        QJsonObject projectData;
        QJsonArray components;
        QJsonArray connections;

        QHash<Gate*, int> componentIds;

        projectData["version"] = 1;
        projectData["name"] = "Logisimp Project";

        int id = 0;

        // Save gates.
        for (Gate* gate : gates)
        {
            QJsonObject component;

            componentIds.insert(gate, id);

            component["id"] = id++;
            component["type"] = gate->getType();
            component["x"] = gate->getX();
            component["y"] = gate->getY();

            components.append(component);
        }

        // Save wires.
        for (Wire* wire : wires)
        {
            Port* start = wire->getStart();
            Port* end = wire->getEnd();

            Gate* startGate = start->getParentGate();
            Gate* endGate = end->getParentGate();

            const auto& outputs =
                startGate->getOutputPorts();

            const auto& inputs =
                endGate->getInputPorts();

            auto startIt = std::find(
                outputs.begin(), outputs.end(), start
                );

            auto endIt = std::find(
                inputs.begin(), inputs.end(), end
                );

            if (startIt == outputs.end() ||
                endIt == inputs.end() ||
                !componentIds.contains(startGate) ||
                !componentIds.contains(endGate))
            {
                qWarning() << "Invalid wire.";
                continue;
            }

            QJsonObject connection;

            connection["startComponent"] =
                componentIds.value(startGate);

            connection["startPort"] =
                static_cast<int>(
                    std::distance(outputs.begin(), startIt)
                    );

            connection["endComponent"] =
                componentIds.value(endGate);

            connection["endPort"] =
                static_cast<int>(
                    std::distance(inputs.begin(), endIt)
                    );

            connections.append(connection);
        }

        projectData["components"] = components;
        projectData["wires"] = connections;

        return projectData;
    }

    bool Canvas::deserialize(const QJsonObject &projectData)
    {
        if (projectData["version"].toInt(-1) != 1)
            return false;

        if (!projectData["components"].isArray())
            return false;

        QJsonArray components =
            projectData["components"].toArray();

        const QStringList validTypes = {
            "AndGate", "OrGate", "NotGate",
            "NandGate", "NorGate", "XorGate",
            "XnorGate", "InputPin", "OutputPin"
        };

        QHash<int, Gate*> restoredGates;
        QSet<int> savedIds;

        // Validate components before clearing the workspace.
        for (const QJsonValue& value : components)
        {
            if (!value.isObject())
                return false;

            QJsonObject component = value.toObject();

            int savedId = component["id"].toInt(-1);

            if (savedId < 0 || savedIds.contains(savedId))
                return false;

            savedIds.insert(savedId);

            if (!validTypes.contains(
                    component["type"].toString()))
                return false;

            if (!component["x"].isDouble() ||
                !component["y"].isDouble())
                return false;
        }

        if (projectData.contains("wires") &&
            !projectData["wires"].isArray())
        {
            return false;
        }

        if (!clearCircuit())
            return false;

        for (const QJsonValue& value : components)
        {
            QJsonObject component = value.toObject();

            QString type = component["type"].toString();

            double x = component["x"].toDouble();
            double y = component["y"].toDouble();

            ComponentKind kind;
            std::unique_ptr<Gate> visualGate;

            if (type == "AndGate")
            {
                kind = ComponentKind::AndGate;
                visualGate = std::make_unique<gui::AndGate>();
            }
            else if (type == "OrGate")
            {
                kind = ComponentKind::OrGate;
                visualGate = std::make_unique<gui::OrGate>();
            }
            else if (type == "NotGate")
            {
                kind = ComponentKind::NotGate;
                visualGate = std::make_unique<gui::NotGate>();
            }
            else if (type == "NandGate")
            {
                kind = ComponentKind::NandGate;
                visualGate = std::make_unique<gui::NandGate>();
            }
            else if (type == "NorGate")
            {
                kind = ComponentKind::NorGate;
                visualGate = std::make_unique<gui::NorGate>();
            }
            else if (type == "XorGate")
            {
                kind = ComponentKind::XorGate;
                visualGate = std::make_unique<gui::XorGate>();
            }
            else if (type == "XnorGate")
            {
                kind = ComponentKind::XnorGate;
                visualGate = std::make_unique<gui::XnorGate>();
            }
            else if (type == "InputPin")
            {
                kind = ComponentKind::InputPin;
                visualGate = std::make_unique<gui::InputPin>();
            }
            else if (type == "OutputPin")
            {
                kind = ComponentKind::OutputPin;
                visualGate = std::make_unique<gui::OutputPin>();
            }
            else
            {
                return false;
            }

            try
            {
                ComponentId id =
                    editorController->add_component(
                        kind,
                        CanvasPosition{x, y}
                        );

                placeGate(visualGate.get(), id, x, y);

                Gate* restoredGate = visualGate.release();

                int savedId = component["id"].toInt();

                restoredGates.insert(savedId, restoredGate);
            }
            catch (const std::exception& e)
            {
                qWarning() << e.what();
                return false;
            }
        }

        QJsonArray connections =
            projectData["wires"].toArray();

        for (const QJsonValue& value : connections)
        {
            if (!value.isObject())
                return false;

            QJsonObject connection = value.toObject();

            int startId =
                connection["startComponent"].toInt(-1);

            int endId =
                connection["endComponent"].toInt(-1);

            int startIndex =
                connection["startPort"].toInt(-1);

            int endIndex =
                connection["endPort"].toInt(-1);

            if (!restoredGates.contains(startId) ||
                !restoredGates.contains(endId))
            {
                return false;
            }

            Gate* startGate = restoredGates.value(startId);
            Gate* endGate = restoredGates.value(endId);

            const auto& outputs =
                startGate->getOutputPorts();

            const auto& inputs =
                endGate->getInputPorts();

            if (startIndex < 0 ||
                startIndex >= static_cast<int>(outputs.size()) ||
                endIndex < 0 ||
                endIndex >= static_cast<int>(inputs.size()))
            {
                return false;
            }

            Port* start = outputs[startIndex];
            Port* end = inputs[endIndex];

            // Reuse existing connection validation.
            if (!validConnection(start, end))
                return false;

            try
            {
                editorController->connect_ports(
                    start->getPortId(),
                    end->getPortId()
                    );

                wires.push_back(new Wire(start, end));
            }
            catch (const std::exception& e)
            {
                qWarning() << e.what();
                return false;
            }
        }

        refreshSimulation();
        update();

        return true;
    }

    bool Canvas::clearCircuit()
    {
        drawingWire = false;
        wireStart = nullptr;

        draggingGate = false;
        panning = false;

        activeTool = PlacementTool::Select;

        while (!gates.empty())
        {
            selectedGate = gates.back();

            const auto previousSize = gates.size();

            deleteSelectedGate();

            if (gates.size() == previousSize)
                return false;
        }

        selectedGate = nullptr;

        update();

        return true;
    }

    int Canvas::getCircuitInputCount() const
    {
        int count = 0;

        for (const Gate* gate : gates)
        {
            if (gate->getType() == "InputPin")
            {
                ++count;
            }
        }

        return count;
    }

    int Canvas::getCircuitOutputCount() const
    {
        int count = 0;

        for (const Gate* gate : gates)
        {
            if (gate->getType() == "OutputPin")
            {
                ++count;
            }
        }

        return count;
    }

    void Canvas::setCustomPlacementTool(CircuitId id, const QString &name, int inputs, int outputs)
    {
        customCircuitId = id;
        customCircuitName = name;

        customInputs = inputs;
        customOutputs = outputs;

        setPlacementTool(PlacementTool::Custom);

        setFocus();
        update();
    }

    void Canvas::placeCustomGate(double x, double y)
    {
        if(customCircuitId == editorController->circuit_id())
        {
            QMessageBox::warning(
                this,
                "Placement Error",
                "A circuit cannot contain itself.");

            cancelPlacement();
            return;
        }

        ComponentId id;
        bool created = false;

        try
        {
            editorController->set_subcircuit_blueprint(
                customCircuitId
                );

            // Create the logical subcircuit.
            id = editorController->add_component(
                ComponentKind::Subcircuit,
                CanvasPosition{x, y}
                );

            created = true;

            // Retrieve the logical port counts.
            int inputs = static_cast<int>(
                editorController->inputs(id).size()
                );

            int outputs = static_cast<int>(
                editorController->outputs(id).size()
                );

            // Create the graphical representation.
            auto visualGate = std::make_unique<gui::CustomGate>(
                customCircuitId,
                customCircuitName,
                inputs,
                outputs
                );

            // Position the gate and bind its ports.
            placeGate(visualGate.get(), id, x, y);

            // Transfer ownership to the Canvas.
            visualGate.release();
        }
        catch (const std::exception& e)
        {
            // Remove an incomplete logical placement.
            if (created)
            {
                try
                {
                    editorController->delete_component(id);
                }
                catch (const std::exception& cleanupError)
                {
                    qWarning() << cleanupError.what();
                }
            }

            cancelPlacement();

            QMessageBox::warning(
                this,
                "Placement Error",
                QString::fromUtf8(e.what())
                );

            return;
        }

        activeTool = PlacementTool::Select;
        update();
    }

    void Canvas::renameCustomGate(CircuitId id, const QString & name)
    {
        for (Gate* gate : gates)
        {
            auto* customGate =
                dynamic_cast<gui::CustomGate*>(gate);

            if (!customGate)
                continue;

            if (customGate->getCircuitId() == id)
            {
                customGate->setCircuitName(name);
            }
        }

        if (customCircuitId == id)
        {
            customCircuitName = name;
        }

        update();
    }

    void Canvas::drawGrid(QPainter &painter)
    {
        QPen gridPen(QColor(60, 60, 60));
        painter.setPen(gridPen);

        double startX = snapToGrid(camera.getX()); 
        double startY = snapToGrid(camera.getY());

        double right = camera.screenToWorldX(width());
        double bottom = camera.screenToWorldY(height());

        for(double x = startX; x < right; x += gridsize)
        {
            double screenX = camera.worldToScreenX(x);
            painter.drawLine(screenX, 0, screenX, height());
        }
        
        for(double y = startY; y < bottom; y += gridsize)
        {
            double screenY = camera.worldToScreenY(y);
            painter.drawLine(0, screenY, width(), screenY);
        }
    }

#ifndef Q_OS_WASM
    void Canvas::initializeGL()
    {
        // OpenGL Initialization
        initializeOpenGLFunctions();
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    }
    void Canvas::resizeGL(int width, int height)
    {
        // Update Viewport/Projection
        glViewport(0, 0, width, height);
    }

#else
    void Canvas::resizeEvent(QResizeEvent* e)
    {
        QWidget::resizeEvent(e);
        // anything resizeGL did with the size, using width() and height()
    }
#endif
    // void Canvas::paintGL()
    // {
    //     QPainter painter(this);

    //     // Draw Background
    //     glClear(GL_COLOR_BUFFER_BIT);

    // Draw Grid
#ifdef Q_OS_WASM
    void Canvas::paintEvent(QPaintEvent*)
#else
        void Canvas::paintGL()
#endif
    {
#ifndef Q_OS_WASM
        glClear(GL_COLOR_BUFFER_BIT);
#endif
        QPainter painter(this);
#ifdef Q_OS_WASM
        painter.fillRect(rect(), QColor(0, 0, 0));   // use your real clear color
#endif
        drawGrid(painter);

        // Draw Wires
        for(Wire *wire : wires)
            drawWire(painter, wire);

        if(drawingWire)
            drawTempWire(painter);

        // Draw Gates / I/O Pins
        for(Gate *gate : gates)
        { 
            // Update Output Display
            if(auto *output = dynamic_cast<gui::OutputPin*>(gate))
            {
                if(!output->getInputPorts().empty())
                {
                    PortId id = output->getInputPorts()[0]->getPortId();
                    output->setDisplayColor(signalColor(id));
                }
            }
            
            double screenX = camera.worldToScreenX(gate->getX());
            double screenY = camera.worldToScreenY(gate->getY());

            painter.save();

            // Indicates selected gate
            if (gate == selectedGate)
            {
                painter.setOpacity(0.5);
            }

            gate->draw(painter, spriteSheet, screenX, screenY, camera.getZoom());

            painter.restore();

            /*
            for(Port *port : gate->getInputPorts())
            {
                drawPort(painter, port);
            }
            for(Port *port : gate->getOutputPorts())
            {
                drawPort(painter, port);
            }
*/
        }

        drawGatePreview(painter);
    }

    
    void Canvas::drawPort(QPainter &painter, Port *port)
    {
        double screenX = camera.worldToScreenX(port->getX());
        double screenY = camera.worldToScreenY(port->getY());

        double radius = 5.0 * camera.getZoom();

        QColor color = signalColor(port->getPortId());
        
        painter.setPen(QPen(color));
        painter.setBrush(QBrush(color));

        painter.drawEllipse(QPointF(screenX, screenY), radius, radius);
        painter.setBrush(Qt::NoBrush);
    }

    void Canvas::drawWire(QPainter &painter, Wire *wire)
    {
        Port *start = wire->getStart();
        Port *end = wire->getEnd();

        QColor color = signalColor(start->getPortId());
        
        QPen wirePen(color);
        wirePen.setWidthF(2.0);
        painter.setPen(wirePen);

        double x1 = camera.worldToScreenX(start->getX());
        double y1 = camera.worldToScreenY(start->getY());

        double x2 = camera.worldToScreenX(end->getX());
        double y2 = camera.worldToScreenY(end->getY());

        painter.drawLine(QPointF(x1, y1), QPointF(x2, y2));
    }

    void Canvas::drawTempWire(QPainter &painter)
    {
        QPen gridPen(QColor(128, 128, 128));
        painter.setPen(gridPen);

        if(wireStart == NULL)
            return;

        double startX = camera.worldToScreenX(wireStart->getX());
        double startY = camera.worldToScreenY(wireStart->getY());

        painter.drawLine(QPointF(startX, startY), mousePosition);
    }

    QColor Canvas::signalColor(PortId portId) const
    {
        try
        {
            LogicVector signal = editorController->value(portId);

            if (signal.width() != 1)
                return QColor(160, 160, 160);

            switch (signal[0])
            {
                case LOW:
                    return QColor(100, 100, 100);

                case HIGH:
                    return QColor(0, 220, 0);

                case UNKNOWN:
                    return QColor(255, 210, 0);

                case ERROR:
                    return QColor(255, 0, 0);
            }
        }

        catch (const std::exception& e)
        {
            qWarning() << "Signal rendering error:"
                       << e.what();
        }

        return QColor(160, 160, 160);
    }

    void Canvas::mousePressEvent(QMouseEvent *event)
    {
        mousePosition = event->position();

        setFocus();

        QPointF worldPos = camera.screenToWorld(event->position());

        double worldX = worldPos.x();
        double worldY = worldPos.y();

        if (event->button() == Qt::RightButton)
        {
            if (activeTool != PlacementTool::Select)
            {
                cancelPlacement();
                return;
            }

            if (drawingWire)
            {
                drawingWire = false;
                wireStart = NULL;

                update();
            }

            deleteSelectedGate();
            deleteWire(findWire(mousePosition));

            return;
        }

        if(event->button() == Qt::LeftButton &&
            activeTool != PlacementTool::Select)
        {
            double x = snapToGrid(worldX);
            double y = snapToGrid(worldY);

            if(activeTool == PlacementTool::Custom)
            {
                placeCustomGate(x, y);
                return;
            }

            ComponentKind kind;
            Gate* visualGate = nullptr;

            switch(activeTool)
            {
            case PlacementTool::And:
                kind = ComponentKind::AndGate;
                visualGate = new gui::AndGate();
                break;

            case PlacementTool::Or:
                kind = ComponentKind::OrGate;
                visualGate = new gui::OrGate();
                break;

            case PlacementTool::Not:
                kind = ComponentKind::NotGate;
                visualGate = new gui::NotGate();
                break;

            case PlacementTool::Nand:
                kind = ComponentKind::NandGate;
                visualGate = new gui::NandGate();
                break;

            case PlacementTool::Nor:
                kind = ComponentKind::NorGate;
                visualGate = new gui::NorGate();
                break;

            case PlacementTool::Xor:
                kind = ComponentKind::XorGate;
                visualGate = new gui::XorGate();
                break;

            case PlacementTool::Xnor:
                kind = ComponentKind::XnorGate;
                visualGate = new gui::XnorGate();
                break;

            case PlacementTool::Input:
                kind = ComponentKind::InputPin;
                visualGate = new gui::InputPin();
                break;

            case PlacementTool::Output:
                kind = ComponentKind::OutputPin;
                visualGate = new gui::OutputPin();
                break;

            default:
                return;

            }

            ComponentId id = editorController->add_component(kind, CanvasPosition{x, y});

            placeGate(visualGate, id, x, y);

            activeTool = PlacementTool::Select;
            update();

            return;
        }

        if(event->button() == Qt::LeftButton)
        {
            Port *clickedPort = findport(worldX, worldY);

            if(clickedPort != NULL)
            {
                // Start wire
                if(!drawingWire && clickedPort->getType() == PortType::OUTPUT)
                {
                    wireStart = clickedPort;
                    drawingWire = true;
                    
                    update();
                    return;
                }

                // Finish wire
                if(drawingWire && clickedPort->getType() == PortType::INPUT
                   && validConnection(wireStart, clickedPort))
                {
                    PortId outputId = wireStart->getPortId();
                    PortId inputId = clickedPort->getPortId();

                    try
                    {
                        editorController->connect_ports(outputId, inputId);

                        wires.push_back(new Wire(wireStart, clickedPort));

                        refreshSimulation();
                    }
                    catch (const std::exception& e)
                    {
                        std::cerr << "Connection failed: "
                                  << e.what() << '\n';

                        wireStart = nullptr;
                        drawingWire = false;
                        update();
                        return;
                    }

                    wireStart = NULL;
                    drawingWire = false;

                    update();
                    return;
                }
            }

            if (drawingWire)
            {
                return;
            }

            selectedGate = NULL;
            draggingGate = false;

            for(auto it = gates.rbegin(); it != gates.rend(); ++it)
            {
                Gate *gate = *it;
                
                if(gate->contains(worldX, worldY))
                {
                    selectedGate = gate;
                    draggingGate = true;

                    dragOffset.setX(worldX - gate->getX());
                    dragOffset.setY(worldY - gate->getY());

                    break;
                }
            }

            update();
        }

        if (event->button() == Qt::MiddleButton)
        {
            panning = true;
            lastMousePosition = event->pos();
        }
    }

    void Canvas::mouseMoveEvent(QMouseEvent *event)
    {
        mousePosition = event->position();

        if (activeTool != PlacementTool::Select)
        {
            update();
            return;
        }

        QPointF worldPos = camera.screenToWorld(event->position());

        double worldX = worldPos.x();
        double worldY = worldPos.y();

        if(drawingWire)
            update();

        if(draggingGate && selectedGate != NULL)
        {
            double newX = worldX - dragOffset.x();
            double newY = worldY - dragOffset.y();

            double snapX = snapToGrid(newX);
            double snapY = snapToGrid(newY);

            if(selectedGate->getX() != snapX ||
               selectedGate->getY() != snapY)
            {
                try
                {
                    editorController->move_component(
                        selectedGate->getComponentId(),
                        CanvasPosition{snapX, snapY});
                
                    selectedGate->setPosition(snapX, snapY);
                }
                catch (const std::exception& e)
                {
                    std::cerr << "Unable to move component: "
                              << e.what() << '\n';
                }
            }
            
            update();
        }

        if(panning)
        {
            QPoint currentPos = event->pos();

            int dx = currentPos.x() - lastMousePosition.x();
            int dy = currentPos.y() - lastMousePosition.y();

            camera.moveScreen(dx, dy);
            
            lastMousePosition = currentPos;

            update();
        }
    }

    void Canvas::mouseReleaseEvent(QMouseEvent *event)
    {
        if(event->button() == Qt::LeftButton)
        {
            draggingGate = false;
        }
        if (event->button() == Qt::MiddleButton)
            panning = false;
    }
    
    void Canvas::mouseDoubleClickEvent(QMouseEvent* event)
    {
        if (event->button() != Qt::LeftButton)
            return;
        
        QPointF worldPos = camera.screenToWorld(event->position());

        double worldX = worldPos.x();
        double worldY = worldPos.y();

        for (Gate *gate : gates)
        {
            gui::InputPin *input = dynamic_cast<gui::InputPin*>(gate);

            if (input == NULL)
                continue;

            if (!input->contains(worldX, worldY))
                continue;

            try
            {
                editorController->toggle_input(input->getComponentId());
                refreshSimulation();
            }
            catch (const std::exception& e)
            {
                std::cerr << "Input toggle failed: "
                          << e.what() << '\n';
            }

            return;
        }
    }

    void Canvas::wheelEvent(QWheelEvent *event)
    {
        int delta = event->angleDelta().y();

        if(delta == 0)
            return;

        double factor = delta > 0 ? 1.1 : 1.0 / 1.1;

        camera.zoomAt(event->position(), factor);

        update();
    }

    void Canvas::keyPressEvent(QKeyEvent *event)
    {
        if (event->key() == Qt::Key_R && !event->isAutoRepeat())
        {
            refreshSimulation();
            return;
        }

        if(event->key() == Qt::Key_W)
            wPressed = true;
        if(event->key() == Qt::Key_A)
            aPressed = true;
        if(event->key() == Qt::Key_S)
            sPressed = true;
        if(event->key() == Qt::Key_D)
            dPressed = true;
    }

    void Canvas::keyReleaseEvent(QKeyEvent *event)
    {
        if (event->key() == Qt::Key_W)
            wPressed = false;
        if (event->key() == Qt::Key_A)
            aPressed = false;
        if (event->key() == Qt::Key_S)
            sPressed = false;
        if (event->key() == Qt::Key_D)
            dPressed = false;
    }

    void Canvas::focusOutEvent(QFocusEvent *event)
    {
        wPressed = false;
        aPressed = false;
        sPressed = false;
        dPressed = false;

        // QOpenGLWidget::focusOutEvent(event);
        CanvasBase::focusOutEvent(event);
    }

    void Canvas::setPlacementTool(PlacementTool tool)
    {
        activeTool = tool;

        setFocus();

        update();
    }

    void Canvas::drawGatePreview(QPainter &painter)
    {
        if(activeTool == PlacementTool::Select)
            return;

        QPointF cursorPos = mapFromGlobal(QCursor::pos());

        if (!rect().contains(cursorPos.toPoint()))
            return;

        if (childAt(cursorPos.toPoint()) != nullptr)
            return;

        QPointF worldPos = camera.screenToWorld(cursorPos);

        double worldX = snapToGrid(worldPos.x());
        double worldY = snapToGrid(worldPos.y());

        QPointF screenPos = camera.worldToScreen(QPointF(worldX, worldY));

        double zoom = camera.getZoom();

        double width = 50.0 * zoom;
        double height = 50.0 * zoom;

        double x = screenPos.x() - width / 2.0;
        double y = screenPos.y() - height / 2.0;

        painter.save();

        painter.setOpacity(0.5);

        switch (activeTool)
        {
        case PlacementTool::And:
            spriteSheet.drawSprite(
                painter, 0, 0, x, y, width, height
                );
            break;

        case PlacementTool::Or:
            spriteSheet.drawSprite(
                painter, 0, 2, x, y, width, height
                );
            break;

        case PlacementTool::Not:
            spriteSheet.drawSprite(
                painter, 1, 2, x, y, width, height
                );
            break;

        case PlacementTool::Nand:
            spriteSheet.drawSprite(
                painter, 0, 1, x, y, width, height
                );
            break;

        case PlacementTool::Nor:
            spriteSheet.drawSprite(
                painter, 1, 0, x, y, width, height
                );
            break;

        case PlacementTool::Xor:
            spriteSheet.drawSprite(
                painter, 0, 3, x, y, width, height
                );
            break;

        case PlacementTool::Xnor:
            spriteSheet.drawSprite(
                painter, 1, 1, x, y, width, height
                );
            break;

        case PlacementTool::Input:
        case PlacementTool::Output:
        {
            double size = 25.0 * zoom;

            QRectF pinRect(
                screenPos.x() - size / 2.0,
                screenPos.y() - size / 2.0,
                size,
                size
                );

            painter.setPen(Qt::black);
            painter.setBrush(QColor(80, 80, 80));
            painter.drawRect(pinRect);

            painter.setPen(Qt::white);
            painter.drawText(
                pinRect,
                Qt::AlignCenter,
                activeTool == PlacementTool::Input
                    ? "IN" : "OUT"
                );

            break;
        }
        case PlacementTool::Custom:
        {
            gui::CustomGate previewGate(
                customCircuitId,
                customCircuitName,
                customInputs,
                customOutputs
                );

            previewGate.draw(
                painter,
                spriteSheet,
                screenPos.x(),
                screenPos.y(),
                zoom
                );

            break;
        }

        default:
            break;
        }
        painter.restore();
    }

    void Canvas::cancelPlacement()
    {
        activeTool = PlacementTool::Select;

        update();
    }
}
