/**
 * @file canvas.h
 * @author Ethan Graham
 * @brief This declares the interactive circuit workspace
 */

/**
 * @class gui::Canvas
 * @brief This class provides an interactive graphical workspace
 *        for circuit components
 *
 * @details
 * Canvas is responsible for displaying and managing the
 * GUI for the workspace of the logic simulator
 *
 * The program uses QOpenGLWidget OpenGl rendering
 * and QPainter for drawing the grid and circuit elements
 *
 * Current Features include:
 * - Rendering a grid-based workspace
 * - Displaying AND, OR, and NOT gates
 * - Dragging a gate using the leftmouse button
 * - Panning the grid using either the middle mouse button
 *   or using the WASD keys
 * - Zooming in and out toward the mouse cursor
 *
 * @note Circuit simulation logic is not yet integrated into
 *       the graphical user interface
 *
 * @see Circuit
 * @see Gate
 * @see Gates
 */

#pragma once

#include <QtGlobal>
#ifdef Q_OS_WASM
  #include <QWidget>
  #include <QResizeEvent>
  using CanvasBase = QWidget;
#else
  #include <QOpenGLWidget>
  #include <QOpenGLFunctions>
  using CanvasBase = QOpenGLWidget;
#endif
#include <QPainter>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QFocusEvent>
#include <QTimer>
#include <QCursor>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonArray>
#include <QJsonObject>
#include <QStringList>
#include <QDebug>
#include <memory>

#include <cmath>
#include <algorithm>
#include <vector>
#include <stdexcept>
#include <exception>

#include "port.h"
#include "spritesheet.h"
#include "Component.h"
#include "gate.h"
#include "gates.h"
#include "camera.h"

// Logic Classes
#include "ProjectController.h"
#include "EditorController.h"
#include "CircuitLayout.h"

class Component;

namespace gui
{
    class Gate;
    class Wire;
    class Port;

    enum class PlacementTool
    {
        Select,
        And,
        Or,
        Not,
        Nand,
        Nor,
        Xor,
        Xnor,
        Input,
        Output,
        Custom
    };

    class Canvas : public CanvasBase
#ifndef Q_OS_WASM
                 , protected QOpenGLFunctions
#endif
    {
        Q_OBJECT

    public:
        /**
         * @brief Canvas constructor
         *
         * Opens an editor on the circuit and starts a runtime
         * instance of it, so the canvas can show live signals.
         *
         * @param controller Project controller that owns the circuit
         * @param layout     Canvas positions of the circuit's components
         * @param circuitId  Circuit to edit on this canvas
         * @param parent     Parent QWidget
         */
        Canvas(ProjectController& controller,
               CircuitLayout& layout,
               CircuitId circuitId,
               QWidget* parent = nullptr);

        ~Canvas() override;

        /**
         * @brief Draws the workspace grid
         *
         * @details
         * Draws vertical and horizontal grid line,
         * based on the current camera position,
         * zoom, and grid spacing
         * 
         * @param painter Painter is used for rendering
         */
        void drawGrid(QPainter&);

        /**
         * @brief Rounds a coordinate down to a grid boundary for circuit objects
         *
         * @param  value Coordinate to align
         * @return Coordinate aligned to the grid
         */
        double snapToGrid(double);

        /**
         * @brief Updates camera's position
         *
         * @details The camera's panning speed
         * determines the displacement of its
         * x/y coordinates, while the zoom magnifies
         * its position relative to the screen
         */
        void updateCamera();

        /**
         * @brief Adds a visual gate to the workspace at a world position
         *
         * @param newGate     Visual gate to place; the canvas takes ownership
         * @param componentId Logical component the gate represents
         * @param worldX      Horizontal world coordinate
         * @param worldY      Vertical world coordinate
         */
        void placeGate(Gate* newGate, ComponentId componentId,
                       double worldX, double worldY);
        void deleteSelectedGate();
        void deleteGate(Gate*);
        Gate* findGate(double worldX, double worldY) const;

        Wire* findWire(const QPointF&) const;
        void deleteWire(Wire*);

        /**
         * @brief Finds the type of port selected at the specified world coordinate
         *
         * @param worldX Horizontal world coordinate
         * @param worldY Vertical world coordinate
         * @return Port type found at world coordinate, NULL if no port found
         */
        Port *findport(double, double);
        void bindPorts(Gate*, ComponentId);

        bool validConnection(Port*, Port*) const;
        bool inputOccupied(Port*) const;

        void refreshSimulation();

        QJsonObject serialize() const;
        bool deserialize(const QJsonObject& projectData);

        bool clearCircuit();

        /// The circuit this canvas edits.
        CircuitId circuitId() const;

        int getCircuitInputCount() const;
        int getCircuitOutputCount() const;

        void setCustomPlacementTool(CircuitId id, const QString& name, int inputs, int outputs);

        void placeCustomGate(double, double);

        void renameCustomGate(CircuitId, const QString&);
        
    protected:
#ifdef Q_OS_WASM
        void paintEvent(QPaintEvent*) override;
        void resizeEvent(QResizeEvent*) override;
#else
        void initializeGL() override;
        void paintGL() override;
        void resizeGL(int width, int height) override;
#endif
        QColor signalColor(PortId) const;

        // Control Events
        /**
         * @brief Processes mouse buttons that are pressed
         *
         * @details
         *
         * The behavior depends on the event that happens
         *
         * Convert the event position to mouse Position coordinates
         *
         * When left button clicked:
         * - Check if mouse clicked a port or a gate
         * - If mouse clicked a port:
         *     - Draw wire from start to end
         *     - drawing wire state is true
         * - If mouse clicked a gate:
         *     - Gate is selected
         *     - Dragging State is true
         *     - Set dragging offset coordinates
         *
         * When middle button is clicked
         * - Set panning state to true
         *
         * @param event QT mouse event
         *
         * @see mouseMoveEvent()
         * @see mouseReleaseEvent()
         * @see screenToWorldX()
         * @see screenToWorldY()
         */
        void mousePressEvent(QMouseEvent *event) override;

        /**
         * @brief Processes mouse movement within the workspace
         *
         * @details
         * The behavor depends on the current interaction state
         *
         * When drawing wire state is true
         * - requests a redraw to the screen
         *
         * When dragging state is true:
         * - Converts mouse coordinates to world coordinates
         * - Applies the drag offset
         * - Snaps the gate position ot the nearest grid point
         * - Requests a redraw of the screen
         * 
         * When panning state is true:
         * - Calculate mouse displacement
         * - Adjust camera position relative to zoom
         * - Requests a redraw to the screen
         *
         * @param event Qt mouse movement event
         *
         * @see mousePressEvent()
         * @see mouseReleaseEvent()
         * @see screenToWorldX()
         * @see screenToWorldY()
         */
        void mouseMoveEvent(QMouseEvent *event) override;
        void mouseReleaseEvent(QMouseEvent *event) override;
        void mouseDoubleClickEvent(QMouseEvent* event) override;

        /**
         * @brief Changes the workspace zoom using the mouse wheel
         *
         * @details
         * Zooming is centered at the current mouse position
         * 
         * The function first records the world coordinates
         * beneath the cursor. It then modifies the zoom factor
         * and recalculates the camera position so the same
         * world point remains beneath the cursor.
         *
         * The zoom factor is limited to [0.5, 10.0].
         *
         * @param event QT mouse wheel event containing the scroll
         *              direction and cursor position
         *
         * @note Each wheel event scales zoom by a factor of 1.1.
         */
        void wheelEvent(QWheelEvent *event) override;
        void keyPressEvent(QKeyEvent *event) override;
        void keyReleaseEvent(QKeyEvent *event) override;

        void focusOutEvent(QFocusEvent* event) override;
        void leaveEvent(QEvent* event) override;

    signals:
        /**
         * @brief Reports a message for the user, such as an error,
         *        to be shown in the window's status bar
         *
         * @param message Text to display
         */
        void statusMessage(const QString& message);

    public slots:
        void setPlacementTool(PlacementTool tool);

    private:
        Spritesheet spriteSheet;

        Camera camera;
        QTimer cameraTimer;

        const double gridsize = 25;

        bool panning = false;
        bool draggingGate = false;
        
        Gate *selectedGate = NULL;
        
        QPoint lastMousePosition;
        QPointF mousePosition;
        QPoint dragOffset;

        bool wPressed = false;
        bool aPressed = false;
        bool sPressed = false;
        bool dPressed = false;

        Port *wireStart = nullptr;
        bool drawingWire = false;

        // Port under the cursor at the last repaint, compared only
        // by address to decide whether the hover highlight changed
        const Port *hoveredPort = nullptr;

        void updateCameraTimer();
        void reportError(const QString& what, const std::exception& e);
        
        std::vector<Gate*> gates;
        std::vector<Wire*> wires;

        ProjectController& projectController;
        CircuitLayout& circuitLayout;
        std::unique_ptr<EditorController> editorController;

        PlacementTool activeTool = PlacementTool::Select;

        void drawGatePreview(QPainter &painter);
        void cancelPlacement();

        CircuitId customCircuitId{0};

        QString customCircuitName;

        int customInputs = 0;
        int customOutputs = 0;
    };
 }
