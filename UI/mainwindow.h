#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
#include <QTreeWidgetItem>
#include <QHash>

#include "ProjectController.h"
#include "CircuitLayout.h"

namespace gui {
class Canvas;
}

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    bool getSelectedCircuitId(CircuitId& id) const;

    bool circuitNameExists(const QString& name) const;

    void refreshProjectTree();
    void createCircuitCanvas(CircuitId id);
    void switchCircuit(CircuitId id);
private:
    void openProjectData(const QByteArray& data);
private slots:
    void on_actionOpen_triggered();
    void on_actionSaveAs_triggered();

    void on_CreateCircuitButton_clicked();
    void on_RenameCircuitButton_clicked();
    void on_CopyCircuitButton_clicked();
    void on_DeleteCircuitButton_clicked();
    void on_PlaceCircuitButton_clicked();
    void on_TruthTableButton_clicked();

    void on_ProjectTree_itemClicked(
        QTreeWidgetItem* item,
        int column
        );

private:
    Ui::MainWindow *ui;
    gui::Canvas *canvas = nullptr;

    ProjectController projectController;
    CircuitLayout circuitLayout;

    QStackedWidget* circuitStack = nullptr;

    QHash<int, gui::Canvas*> circuitCanvases;
};
#endif // MAINWINDOW_H
