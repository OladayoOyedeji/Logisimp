#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include "canvas.h"

#include <QButtonGroup>
#include <QToolButton>
#include <QDockWidget>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QInputDialog>
#include <QLineEdit>
#include <QTreeWidgetItemIterator>
#include "projectserializer.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QStatusBar>
#include <QApplication>
#include <QElapsedTimer>
#include "truthtabledialog.h"
#include "TruthTable.h"
#include "Circuit.h"

namespace
{
    // Bigger tables freeze the window while they compute. The web build has
    // one thread, so it gets a smaller limit (about 0.3 s instead of ~4 s).
#ifdef Q_OS_WASM
    constexpr int MAX_TRUTH_TABLE_BITS_SHOWN = 12;
#else
    constexpr int MAX_TRUTH_TABLE_BITS_SHOWN = 16;
#endif
}
#include <QDebug>
#include <QJsonArray>
#include <QStringList>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    ui->ProjectDock->setFeatures(
        QDockWidget::NoDockWidgetFeatures
        );

    ui->ProjectDock->setAllowedAreas(
        Qt::LeftDockWidgetArea
        );

    addDockWidget(
        Qt::LeftDockWidgetArea,
        ui->ProjectDock
        );

    ui->ProjectTree->setHeaderHidden(true);

    setWindowTitle("Logisimp");
    resize(1200, 800);

    ::Circuit& circuit = projectController.create_circuit();

    projectController.set_circuit_name(
        circuit.id(),
        "Main"
        );

    ui->GateToolBar->setParent(this);

    circuitStack = new QStackedWidget(this);

    setCentralWidget(circuitStack);

    createCircuitCanvas(circuit.id());

    refreshProjectTree();

    switchCircuit(circuit.id());

    // Connect UI signals to Canvas slots
    connect(ui->AndButton,
            &QToolButton::clicked,
            this,
            [this]()
            {
                if(canvas)
                    canvas->setPlacementTool(gui::PlacementTool::And);
            });
    connect(ui->OrButton,
            &QToolButton::clicked,
            this,
            [this]()
            {
                if(canvas)
                    canvas->setPlacementTool(gui::PlacementTool::Or);
            });
    connect(ui->NotButton,
            &QToolButton::clicked,
            this,
            [this]()
            {
                if(canvas)
                    canvas->setPlacementTool(gui::PlacementTool::Not);
            });
    connect(ui->NandButton,
            &QToolButton::clicked,
            this,
            [this]()
            {
                if(canvas)
                    canvas->setPlacementTool(gui::PlacementTool::Nand);
            });
    connect(ui->NorButton,
            &QToolButton::clicked,
            this,
            [this]()
            {
                if(canvas)
                    canvas->setPlacementTool(gui::PlacementTool::Nor);
            });
    connect(ui->XorButton,
            &QToolButton::clicked,
            this,
            [this]()
            {
                if(canvas)
                    canvas->setPlacementTool(gui::PlacementTool::Xor);
            });
    connect(ui->XnorButton,
            &QToolButton::clicked,
            this,
            [this]()
            {
                if(canvas)
                    canvas->setPlacementTool(gui::PlacementTool::Xnor);
            });
    connect(ui->InputButton,
            &QToolButton::clicked,
            this,
            [this]()
            {
                if(canvas)
                    canvas->setPlacementTool(gui::PlacementTool::Input);
            });
    connect(ui->OutputButton,
            &QToolButton::clicked,
            this,
            [this]()
            {
                if(canvas)
                    canvas->setPlacementTool(gui::PlacementTool::Output);
            });
}

MainWindow::~MainWindow()
{
    delete takeCentralWidget();

    canvas = nullptr;
    circuitStack = nullptr;

    circuitCanvases.clear();

    delete ui;
}

bool MainWindow::getSelectedCircuitId(CircuitId &id) const
{
    QTreeWidgetItem* item =
        ui->ProjectTree->currentItem();

    if (!item)
        return false;

    QVariant data = item->data(0, Qt::UserRole);

    if(!data.isValid())
        return false;

    bool ok = false;

    int value = data.toInt(&ok);

    if(!ok)
        return false;

    id = CircuitId{value};

    return true;
}

bool MainWindow::circuitNameExists(const QString &name) const
{
    for (const CircuitInfo& info :
         projectController.circuit_infos())
    {
        QString existingName =
            QString::fromStdString(info.name);

        if (existingName.compare(
                name, Qt::CaseInsensitive) == 0)
        {
            return true;
        }
    }

    return false;
}

void MainWindow::refreshProjectTree()
{
    ui->ProjectTree->clear();

    QTreeWidgetItem* projectItem =
        new QTreeWidgetItem(ui->ProjectTree);

    projectItem->setText(0, "My Project");

    for (const CircuitInfo& info :
         projectController.circuit_infos())
    {
        QTreeWidgetItem* circuitItem =
            new QTreeWidgetItem(projectItem);

        circuitItem->setText(
            0,
            QString::fromStdString(info.name)
            );

        circuitItem->setData(
            0,
            Qt::UserRole,
            info.id.value
            );
    }

    projectItem->setExpanded(true);
}

void MainWindow::createCircuitCanvas(CircuitId id)
{
   int key = id.value;

    // Prevent duplicate workspaces.
    if (circuitCanvases.contains(key))
        return;

    gui::Canvas* newCanvas = new gui::Canvas(
        projectController,
        circuitLayout,
        id,
        circuitStack
        );

    circuitStack->addWidget(newCanvas);

    // Show canvas errors in the status bar, where users can see them.
    connect(newCanvas, &gui::Canvas::statusMessage,
            this, [this](const QString& message)
            {
                statusBar()->showMessage(message, 8000);
            });

    circuitCanvases.insert(key, newCanvas);
}

void MainWindow::switchCircuit(CircuitId id)
{
    int key = id.value;

    if (!circuitCanvases.contains(key))
    {
        createCircuitCanvas(id);
    }

    canvas = circuitCanvases.value(key);

    circuitStack->setCurrentWidget(canvas);

    // Move gate toolbar to active Canvas.
    ui->GateToolBar->setParent(canvas);
    ui->GateToolBar->move(10, 10);
    ui->GateToolBar->adjustSize(); // Fit the buttons, not the .ui's fixed size.
    ui->GateToolBar->show();
    ui->GateToolBar->raise();

    // Highlight currently active circuit
    QTreeWidgetItemIterator it(ui->ProjectTree);

    while (*it)
    {
        QVariant data = (*it)->data(0, Qt::UserRole);

        if (data.isValid() && data.toInt() == id.value)
        {
            ui->ProjectTree->setCurrentItem(*it);
            break;
        }

        ++it;
    }

    canvas->setFocus();
    canvas->update();
}

void MainWindow::on_actionOpen_triggered()
{
    // getOpenFileContent works on every platform. In the browser it is
    // the only way to read a file the user picks; it returns at once
    // and calls back once the file has been read.
    QFileDialog::getOpenFileContent(
        "Logisimp Files (*.logisimp)",
        [this](const QString& fileName, const QByteArray& data)
        {
            if (fileName.isEmpty())
                return; // Cancelled.

            openProjectData(data);
        },
        this
        );
}

void MainWindow::openProjectData(const QByteArray& data)
{
    QJsonObject projectData;

    if (!gui::ProjectSerializer::fromBytes(data, projectData))
    {
        QMessageBox::warning(
            this,
            "Loading Error",
            "Unable to load project file."
            );

        return;
    }

    if (projectData["version"].toInt(-1) != 1)
    {
        QMessageBox::warning(
            this,
            "Loading Error",
            "Unsupported project version."
            );

        return;
    }

    if (!canvas->deserialize(projectData))
    {
        QMessageBox::warning(
            this,
            "Loading Error",
            "Unable to reconstruct the circuit."
            );

        return;
    }

    statusBar()->showMessage("Project loaded.", 4000);
}

void MainWindow::on_actionSaveAs_triggered()
{
    QJsonObject projectData = canvas->serialize();

#ifdef Q_OS_WASM
    // The browser has no file system to write to: hand the bytes to
    // the browser, which downloads them or asks where to save them.
    QFileDialog::saveFileContent(
        gui::ProjectSerializer::toBytes(projectData),
        "project.logisimp",
        this
        );

    statusBar()->showMessage("Project downloaded.", 4000);
#else
    QString filePath = QFileDialog::getSaveFileName(
        this,
        "Save Project",
        "",
        "Logisimp Files (*.logisimp)"
        );

    if (filePath.isEmpty())
        return;

    if (!filePath.endsWith(".logisimp",
                           Qt::CaseInsensitive))
    {
        filePath += ".logisimp";
    }

    if (!gui::ProjectSerializer::save(
            filePath, projectData))
    {
        QMessageBox::warning(
            this,
            "Saving Error",
            "Failed to save project."
            );

        return;
    }

    statusBar()->showMessage("Project saved.", 4000);
#endif
}

void MainWindow::on_CreateCircuitButton_clicked()
{
    bool ok;

    QString name = QInputDialog::getText(
        this,
        "Create Circuit",
        "Circuit name:",
        QLineEdit::Normal,
        "",
        &ok
        );

    name = name.trimmed();

    if (!ok || name.isEmpty())
        return;

    // Check for duplicate names
    for (const CircuitInfo& info :
         projectController.circuit_infos())
    {
        QString existingName =
            QString::fromStdString(info.name);

        if (existingName.compare(
                name, Qt::CaseInsensitive) == 0)
        {
            QMessageBox::warning(
                this,
                "Circuit Error",
                "A circuit with this name already exists."
                );

            return;
        }
    }

    try
    {
        ::Circuit& circuit =
            projectController.create_circuit();

        projectController.set_circuit_name(
            circuit.id(),
            name.toStdString()
            );

        createCircuitCanvas(circuit.id());

        refreshProjectTree();

        switchCircuit(circuit.id());
    }
    catch (const std::exception& e)
    {
        refreshProjectTree();

        QMessageBox::warning(
            this,
            "Circuit Error",
            QString::fromUtf8(e.what())
            );
    }
}

void MainWindow::on_RenameCircuitButton_clicked()
{
    CircuitId id{0};

    if (!getSelectedCircuitId(id))
        return;

    QString oldName = QString::fromStdString(
        projectController.circuit_name(id)
        );

    bool ok = false;

    QString newName = QInputDialog::getText(
        this,
        "Rename Circuit",
        "New circuit name:",
        QLineEdit::Normal,
        oldName,
        &ok
        );

    newName = newName.trimmed();

    if (!ok || newName.isEmpty())
        return;

    if (newName == oldName)
        return;

    if (newName.compare(
            oldName, Qt::CaseInsensitive) != 0 &&
        circuitNameExists(newName))
    {
        QMessageBox::warning(
            this,
            "Circuit Error",
            "A circuit with this name already exists."
            );

        return;
    }

    try
    {
        projectController.set_circuit_name(
            id,
            newName.toStdString()
            );

        refreshProjectTree();

        switchCircuit(id);
    }
    catch (const std::exception& e)
    {
        QMessageBox::warning(
            this,
            "Circuit Error",
            QString::fromUtf8(e.what())
            );
    }
}

void MainWindow::on_CopyCircuitButton_clicked()
{
    CircuitId sourceId{0};

    if (!getSelectedCircuitId(sourceId))
        return;

    gui::Canvas* sourceCanvas =
        circuitCanvases.value(sourceId.value, nullptr);

    if (!sourceCanvas)
        return;

    QString sourceName = QString::fromStdString(
        projectController.circuit_name(sourceId)
        );

    bool ok = false;

    QString name = QInputDialog::getText(
        this,
        "Copy Circuit",
        "New circuit name:",
        QLineEdit::Normal,
        sourceName + " Copy",
        &ok
        );

    name = name.trimmed();

    if (!ok || name.isEmpty())
        return;

    if (circuitNameExists(name))
    {
        QMessageBox::warning(
            this,
            "Circuit Error",
            "A circuit with this name already exists."
            );

        return;
    }

    try
    {
        // Capture the original circuit.
        QJsonObject data = sourceCanvas->serialize();

        // Create an empty logical circuit.
        ::Circuit& newCircuit =
            projectController.create_circuit();

        CircuitId newId = newCircuit.id();

        projectController.set_circuit_name(
            newId,
            name.toStdString()
            );

        // Create its graphical workspace.
        createCircuitCanvas(newId);

        gui::Canvas* newCanvas =
            circuitCanvases.value(newId.value);

        // Reconstruct gates and wires.
        if (!newCanvas->deserialize(data))
        {
            refreshProjectTree();

            QMessageBox::warning(
                this,
                "Copy Error",
                "The circuit could not be fully copied."
                );

            return;
        }

        refreshProjectTree();

        switchCircuit(newId);
    }
    catch (const std::exception& e)
    {
        refreshProjectTree();

        QMessageBox::warning(
            this,
            "Circuit Error",
            QString::fromUtf8(e.what())
            );
    }
}

void MainWindow::on_DeleteCircuitButton_clicked()
{
    CircuitId id{0};

    // Retrieve the selected circuit.
    if (!getSelectedCircuitId(id))
        return;

    const auto circuits =
        projectController.circuit_infos();

    // Prevent deletion of the last circuit.
    if (circuits.size() <= 1)
    {
        QMessageBox::warning(
            this,
            "Delete Circuit",
            "The project must contain at least one circuit."
            );

        return;
    }

    QString name = QString::fromStdString(
        projectController.circuit_name(id)
        );

    // Confirm deletion.
    auto answer = QMessageBox::question(
        this,
        "Delete Circuit",
        QString("Are you sure you want to delete \"%1\"?")
            .arg(name),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
        );

    if (answer != QMessageBox::Yes)
        return;

    // Find a replacement circuit.
    CircuitId replacementId{0};

    for (const CircuitInfo& info : circuits)
    {
        if (info.id.value != id.value)
        {
            replacementId = info.id;
            break;
        }
    }

    // Retrieve the Canvas being deleted.
    gui::Canvas* oldCanvas =
        circuitCanvases.value(id.value, nullptr);

    try
    {
        // Find the logical circuit.
        ::Circuit* targetCircuit = nullptr;

        for (::Circuit* circuit :
             projectController.circuits())
        {
            if (circuit->id().value == id.value)
            {
                targetCircuit = circuit;
                break;
            }
        }

        if (!targetCircuit)
            return;

        // Retrieve active simulation instances.
        const auto instances =
            projectController.instances(id);

        // Reject deletion of nested instances.
        for (const RuntimePath& instance : instances)
        {
            if (!instance.placements.empty())
            {
                QMessageBox::warning(
                    this,
                    "Delete Circuit",
                    "This circuit is being used as a subcircuit."
                    );

                return;
            }
        }

        // Move the toolbar to another Canvas.
        switchCircuit(replacementId);

        // Stop active root simulations.
        for (const RuntimePath& instance : instances)
        {
            projectController.stop(instance);
        }

        // Remove the logical circuit.
        projectController.remove_circuit(*targetCircuit);

        // Remove stored component positions.
        circuitLayout.clear(id);

        // Remove the graphical workspace.
        circuitCanvases.remove(id.value);

        if (oldCanvas)
        {
            circuitStack->removeWidget(oldCanvas);
            delete oldCanvas;
        }

        refreshProjectTree();

        switchCircuit(replacementId);
    }
    catch (const std::exception& e)
    {
        QMessageBox::warning(
            this,
            "Delete Circuit Error",
            QString::fromUtf8(e.what())
            );
    }
}

void MainWindow::on_PlaceCircuitButton_clicked()
{
    if (!canvas)
        return;

    QStringList names;
    std::vector<CircuitId> ids;

    for (const CircuitInfo& info :
         projectController.circuit_infos())
    {
        gui::Canvas* sourceCanvas =
            circuitCanvases.value(
                info.id.value, nullptr
                );

        // Prevent direct self-reference.
        if (!sourceCanvas || sourceCanvas == canvas)
            continue;

        names.append(
            QString::fromStdString(info.name)
            );

        ids.push_back(info.id);
    }

    if (names.isEmpty())
    {
        QMessageBox::information(
            this,
            "Place Circuit",
            "There are no other circuits available."
            );

        return;
    }

    bool ok = false;

    QString selected = QInputDialog::getItem(
        this,
        "Place Circuit",
        "Select a circuit:",
        names,
        0,
        false,
        &ok
        );

    if (!ok)
        return;

    int index = names.indexOf(selected);

    if (index < 0)
        return;

    CircuitId id = ids[index];

    gui::Canvas* sourceCanvas =
        circuitCanvases.value(id.value, nullptr);

    if (!sourceCanvas)
        return;

    canvas->setCustomPlacementTool(
        id,
        selected,
        sourceCanvas->getCircuitInputCount(),
        sourceCanvas->getCircuitOutputCount()
        );
}

void MainWindow::on_ProjectTree_itemClicked(QTreeWidgetItem *item, int column)
{
    if (!item)
        return;

    QVariant data = item->data(0, Qt::UserRole);

    if (!data.isValid())
        return;

    CircuitId id{data.toInt()};

    switchCircuit(id);
}

void MainWindow::on_TruthTableButton_clicked()
{
    if (!canvas)
        return;

    CircuitId id = canvas->circuitId();

    const ::Circuit* circuit = nullptr;
    for (const ::Circuit* candidate : projectController.circuits())
    {
        if (candidate->id() == id)
            circuit = candidate;
    }

    if (!circuit)
        return;

    QString name = QString::fromStdString(circuit->name());

    if (circuit->output_pins().empty())
    {
        QMessageBox::information(
            this,
            "Truth Table",
            "Add at least one output pin to \"" + name + "\" to see its truth table."
            );
        return;
    }

    int bits = truth_table_input_bits(*circuit);

    if (bits > MAX_TRUTH_TABLE_BITS_SHOWN)
    {
        QMessageBox::information(
            this,
            "Truth Table",
            QString("\"%1\" has %2 input bits. Truth tables are limited to %3 "
                    "(%4 rows).")
                .arg(name)
                .arg(bits)
                .arg(MAX_TRUTH_TABLE_BITS_SHOWN)
                .arg(1 << MAX_TRUTH_TABLE_BITS_SHOWN)
            );
        return;
    }

    TruthTable table;
    QElapsedTimer timer;

    QApplication::setOverrideCursor(Qt::WaitCursor);
    timer.start();

    try
    {
        table = generate_truth_table(*circuit);
    }
    catch (const std::exception& e)
    {
        QApplication::restoreOverrideCursor();
        QMessageBox::warning(this, "Truth Table", QString::fromUtf8(e.what()));
        return;
    }

    qint64 elapsed = timer.elapsed();
    QApplication::restoreOverrideCursor();

    QString summary =
        QString("%1 rows, computed in %2 ms on %3 thread%4. "
                "Each row starts from a reset circuit, so circuits that "
                "store a value, like latches, show X where they would hold it.")
            .arg(table.rows.size())
            .arg(elapsed)
            .arg(table.threads_used)
            .arg(table.threads_used == 1 ? "" : "s");

    auto* dialog = new gui::TruthTableDialog(std::move(table), name, summary, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->show();
}
