/**
 * @file truthtabledialog.h
 * @brief Dialog that shows a circuit's truth table.
 */

#pragma once

#include <QDialog>

#include "TruthTable.h"

namespace gui
{
    /**
     * @class TruthTableDialog
     * @brief Shows a computed truth table, with a button to copy it as text
     *
     * Input columns come first, then output columns. Unknown and error
     * values are tinted, and rows that did not settle are marked red.
     */
    class TruthTableDialog : public QDialog
    {
        Q_OBJECT

    public:
        /**
         * @param table   Table to show; the dialog keeps its own copy
         * @param title   Circuit name for the window title
         * @param summary One line describing how the table was computed
         * @param parent  Parent widget
         */
        TruthTableDialog(TruthTable table,
                         const QString& title,
                         const QString& summary,
                         QWidget* parent = nullptr);

    private:
        TruthTable table;
    };
}
