#include "editor/PropertyPanel.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>

namespace teleport {

PropertyPanel::PropertyPanel(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);

    auto* title = new QLabel("Properties");
    title->setStyleSheet("font-weight: bold; font-size: 13px;");
    layout->addWidget(title);

    // Screen info
    auto* infoGroup = new QGroupBox("Screen");
    auto* infoLayout = new QFormLayout(infoGroup);

    m_nameEdit = new QLineEdit;
    infoLayout->addRow("Name:", m_nameEdit);

    m_typeLabel = new QLabel("-");
    infoLayout->addRow("Type:", m_typeLabel);

    m_visibleCheck = new QCheckBox("Visible");
    m_visibleCheck->setChecked(true);
    infoLayout->addRow(m_visibleCheck);

    layout->addWidget(infoGroup);

    // Source region
    auto* srcGroup = new QGroupBox("Source Region");
    auto* srcLayout = new QFormLayout(srcGroup);

    auto createSpinBox = [this]() {
        auto* sb = new QDoubleSpinBox;
        sb->setRange(0.0, 1.0);
        sb->setSingleStep(0.01);
        sb->setDecimals(4);
        return sb;
    };

    m_srcX = createSpinBox();
    m_srcY = createSpinBox();
    m_srcW = createSpinBox();
    m_srcH = createSpinBox();
    m_srcW->setValue(1.0);
    m_srcH->setValue(1.0);

    srcLayout->addRow("X:", m_srcX);
    srcLayout->addRow("Y:", m_srcY);
    srcLayout->addRow("W:", m_srcW);
    srcLayout->addRow("H:", m_srcH);

    layout->addWidget(srcGroup);

    // Vertex table
    auto* vertGroup = new QGroupBox("Vertices");
    auto* vertLayout = new QVBoxLayout(vertGroup);

    m_vertexTable = new QTableWidget(0, 2);
    m_vertexTable->setHorizontalHeaderLabels({"X", "Y"});
    m_vertexTable->horizontalHeader()->setStretchLastSection(true);
    m_vertexTable->setMaximumHeight(200);
    vertLayout->addWidget(m_vertexTable);

    layout->addWidget(vertGroup);
    layout->addStretch();

    setFixedWidth(250);

    // Connections
    connect(m_nameEdit, &QLineEdit::textChanged, this, &PropertyPanel::applyToScreen);
    connect(m_visibleCheck, &QCheckBox::toggled, this, &PropertyPanel::applyToScreen);
    connect(m_srcX, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PropertyPanel::applyToScreen);
    connect(m_srcY, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PropertyPanel::applyToScreen);
    connect(m_srcW, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PropertyPanel::applyToScreen);
    connect(m_srcH, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PropertyPanel::applyToScreen);
    connect(m_vertexTable, &QTableWidget::cellChanged, this, &PropertyPanel::applyToScreen);

    clearScreen();
}

void PropertyPanel::setScreen(ScreenShape* screen)
{
    m_screen = screen;
    setEnabled(true);
    updateFromScreen();
}

void PropertyPanel::clearScreen()
{
    m_screen = nullptr;
    setEnabled(false);
    m_nameEdit->clear();
    m_typeLabel->setText("-");
    m_visibleCheck->setChecked(false);
    m_srcX->setValue(0);
    m_srcY->setValue(0);
    m_srcW->setValue(1);
    m_srcH->setValue(1);
    m_vertexTable->setRowCount(0);
}

void PropertyPanel::updateFromScreen()
{
    if (!m_screen) return;
    m_updating = true;

    m_nameEdit->setText(m_screen->name);
    m_typeLabel->setText(m_screen->type == ScreenShape::Quad ? "Quad" : "Polygon");
    m_visibleCheck->setChecked(m_screen->visible);

    m_srcX->setValue(m_screen->sourceRegion.x());
    m_srcY->setValue(m_screen->sourceRegion.y());
    m_srcW->setValue(m_screen->sourceRegion.width());
    m_srcH->setValue(m_screen->sourceRegion.height());

    m_vertexTable->setRowCount(static_cast<int>(m_screen->vertices.size()));
    for (int i = 0; i < static_cast<int>(m_screen->vertices.size()); ++i) {
        auto* xItem = new QTableWidgetItem(QString::number(m_screen->vertices[i].x(), 'f', 1));
        auto* yItem = new QTableWidgetItem(QString::number(m_screen->vertices[i].y(), 'f', 1));
        m_vertexTable->setItem(i, 0, xItem);
        m_vertexTable->setItem(i, 1, yItem);
    }

    m_updating = false;
}

void PropertyPanel::applyToScreen()
{
    if (!m_screen || m_updating) return;

    m_screen->name = m_nameEdit->text();
    m_screen->visible = m_visibleCheck->isChecked();
    m_screen->sourceRegion = QRectF(m_srcX->value(), m_srcY->value(),
                                     m_srcW->value(), m_srcH->value());

    // Update vertices from table
    for (int i = 0; i < m_vertexTable->rowCount() && i < static_cast<int>(m_screen->vertices.size()); ++i) {
        auto* xItem = m_vertexTable->item(i, 0);
        auto* yItem = m_vertexTable->item(i, 1);
        if (xItem && yItem) {
            m_screen->vertices[i] = QPointF(xItem->text().toDouble(), yItem->text().toDouble());
        }
    }

    emit screenModified();
}

} // namespace teleport
