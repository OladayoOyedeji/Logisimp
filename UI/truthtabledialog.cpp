#include "truthtabledialog.h"

#include <QAbstractTableModel>
#include <QApplication>
#include <QClipboard>
#include <QColor>
#include <QDialogButtonBox>
#include <QFont>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableView>
#include <QVBoxLayout>

namespace gui
{
    namespace
    {
        /// Most significant bit first, as people read binary numbers.
        QString bitsText(const LogicVector& value)
        {
            QString text;
            for (int bit = value.width(); bit-- > 0;)
                text += QString::fromStdString(to_string(value[bit]));
            return text;
        }

        bool isBinary(const LogicVector& value)
        {
            for (int bit = 0; bit < value.width(); ++bit)
            {
                if (value[bit] != LOW && value[bit] != HIGH)
                    return false;
            }
            return true;
        }

        /// Read-only view of a TruthTable. Cells are formatted on demand,
        /// so large tables cost no more than the rows on screen.
        class TruthTableModel : public QAbstractTableModel
        {
        public:
            TruthTableModel(const TruthTable& table, QObject* parent)
                : QAbstractTableModel(parent), table(table)
            {}

            int rowCount(const QModelIndex& parent = {}) const override
            {
                return parent.isValid() ? 0 : int(table.rows.size());
            }

            int columnCount(const QModelIndex& parent = {}) const override
            {
                return parent.isValid()
                    ? 0
                    : int(table.input_names.size() + table.output_names.size());
            }

            QVariant data(const QModelIndex& index, int role) const override
            {
                if (!index.isValid())
                    return {};

                const TruthTableRow& row = table.rows[index.row()];
                const LogicVector& value = cell(row, index.column());

                switch (role)
                {
                case Qt::DisplayRole:
                    return bitsText(value);

                case Qt::TextAlignmentRole:
                    return int(Qt::AlignCenter);

                case Qt::BackgroundRole:
                    if (!row.settled)
                        return QColor(255, 200, 200);
                    if (!isBinary(value))
                        return QColor(255, 235, 150);
                    if (isOutput(index.column()))
                        return QColor(225, 240, 255);
                    return {};

                case Qt::ForegroundRole:
                    // Fixed so the tints above stay readable in dark themes.
                    if (!row.settled || !isBinary(value) || isOutput(index.column()))
                        return QColor(Qt::black);
                    return {};

                case Qt::ToolTipRole:
                    if (!row.settled)
                        return QStringLiteral("The circuit did not settle for this input");
                    return {};
                }

                return {};
            }

            QVariant headerData(int section, Qt::Orientation orientation,
                                int role) const override
            {
                if (role == Qt::DisplayRole)
                {
                    if (orientation == Qt::Vertical)
                        return section;

                    std::size_t inputs = table.input_names.size();
                    std::size_t s = std::size_t(section);
                    return QString::fromStdString(
                        s < inputs ? table.input_names[s]
                                   : table.output_names[s - inputs]);
                }

                if (role == Qt::FontRole && orientation == Qt::Horizontal
                    && isOutput(section))
                {
                    QFont font;
                    font.setBold(true);
                    return font;
                }

                return QAbstractTableModel::headerData(section, orientation, role);
            }

        private:
            bool isOutput(int column) const
            {
                return std::size_t(column) >= table.input_names.size();
            }

            const LogicVector& cell(const TruthTableRow& row, int column) const
            {
                std::size_t inputs = table.input_names.size();
                std::size_t c = std::size_t(column);
                return c < inputs ? row.inputs[c] : row.outputs[c - inputs];
            }

            const TruthTable& table;
        };
    }

    TruthTableDialog::TruthTableDialog(TruthTable tableData,
                                       const QString& title,
                                       const QString& summary,
                                       QWidget* parent)
        : QDialog(parent), table(std::move(tableData))
    {
        setWindowTitle("Truth Table: " + title);
        resize(520, 560);

        auto* layout = new QVBoxLayout(this);

        auto* info = new QLabel(summary, this);
        info->setWordWrap(true);
        layout->addWidget(info);

        auto* view = new QTableView(this);
        view->setModel(new TruthTableModel(table, view));
        view->setSelectionMode(QAbstractItemView::NoSelection);
        view->setEditTriggers(QAbstractItemView::NoEditTriggers);
        view->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        view->verticalHeader()->setDefaultSectionSize(
            view->fontMetrics().height() + 6);
        layout->addWidget(view);

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
        QPushButton* copy =
            buttons->addButton("Copy as Text", QDialogButtonBox::ActionRole);

        connect(copy, &QPushButton::clicked, this, [this]()
        {
            QApplication::clipboard()->setText(
                QString::fromStdString(to_string(table)));
        });
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

        layout->addWidget(buttons);
    }
}
