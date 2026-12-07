#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include "canvas.h"

#include <QButtonGroup>
#include <QToolButton>

#include "projectserializer.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QDebug>
#include <QJsonArray>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    setWindowTitle("Logisimp");
    resize(1200, 800);

    canvas = new gui::Canvas(this);

    ui->GateToolBar->setParent(canvas);

    setCentralWidget(canvas);

    // Connect UI signals to Canvas slots
    connect(ui->AndButton, &QToolButton::clicked,
            canvas, [this]()
            {
                canvas->setPlacementTool(gui::PlacementTool::And);
            });
    connect(ui->OrButton, &QToolButton::clicked,
            canvas, [this]()
            {
                canvas->setPlacementTool(gui::PlacementTool::Or);
            });
    connect(ui->NotButton, &QToolButton::clicked,
            canvas, [this]()
            {
                canvas->setPlacementTool(gui::PlacementTool::Not);
            });
    connect(ui->NandButton, &QToolButton::clicked,
            canvas, [this]()
            {
                canvas->setPlacementTool(gui::PlacementTool::Nand);
            });
    connect(ui->NorButton, &QToolButton::clicked,
            canvas, [this]()
            {
                canvas->setPlacementTool(gui::PlacementTool::Nor);
            });
    connect(ui->XorButton, &QToolButton::clicked,
            canvas, [this]()
            {
                canvas->setPlacementTool(gui::PlacementTool::Xor);
            });
    connect(ui->XnorButton, &QToolButton::clicked,
            canvas, [this]()
            {
                canvas->setPlacementTool(gui::PlacementTool::Xnor);
            });
    connect(ui->InputButton, &QToolButton::clicked,
            canvas, [this]()
            {
                canvas->setPlacementTool(gui::PlacementTool::Input);
            });
    connect(ui->OutputButton, &QToolButton::clicked,
            canvas, [this]()
            {
                canvas->setPlacementTool(gui::PlacementTool::Output);
            });
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_actionOpen_triggered()
{
    qDebug() << "Open action triggered!";

    QString filePath = QFileDialog::getOpenFileName(
        this,
        "Open Project",
        "",
        "Logisimp Files (*.logisimp)"
        );

    qDebug() << "Selected file:" << filePath;

    if (filePath.isEmpty())
    {
        qDebug() << "No file selected.";
        return;
    }

    QJsonObject projectData;

    if (!gui::ProjectSerializer::load(
            filePath, projectData))
    {
        qDebug() << "Loading failed!";

        QMessageBox::warning(
            this,
            "Loading Error",
            "Unable to load project file."
            );

        return;
    }

    qDebug() << "JSON successfully parsed.";
    qDebug() << "Version:" << projectData["version"];

    if (projectData["version"].toInt(-1) != 1)
    {
        QMessageBox::warning(
            this,
            "Loading Error",
            "Unsupported project version."
            );

        return;
    }

    qDebug() << "Project loaded successfully!";
    qDebug() << projectData;

    if (!canvas->deserialize(projectData))
    {
        QMessageBox::warning(
            this,
            "Loading Error",
            "Unable to reconstruct the circuit."
            );

        return;
    }

    QMessageBox::information(
        this,
        "Loading Successful",
        "Circuit restored successfully!"
        );
}

void MainWindow::on_actionSaveAs_triggered()
{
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

    QJsonObject projectData = canvas->serialize();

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

    QMessageBox::information(
        this,
        "Saving Successful",
        "Project saved successfully!"
        );
}
