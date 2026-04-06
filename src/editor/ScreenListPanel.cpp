#include "editor/ScreenListPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>

namespace teleport {

ScreenListPanel::ScreenListPanel(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);

    auto* label = new QLabel("Screens");
    label->setStyleSheet("font-weight: bold; font-size: 13px;");
    layout->addWidget(label);

    m_list = new QListWidget;
    m_list->setSelectionMode(QAbstractItemView::SingleSelection);
    layout->addWidget(m_list);

    auto* btnRow1 = new QHBoxLayout;
    m_addQuadBtn = new QPushButton("+ Quad");
    m_addPolyBtn = new QPushButton("+ Polygon");
    btnRow1->addWidget(m_addQuadBtn);
    btnRow1->addWidget(m_addPolyBtn);
    layout->addLayout(btnRow1);

    m_deleteBtn = new QPushButton("Delete");
    m_deleteBtn->setEnabled(false);
    layout->addWidget(m_deleteBtn);

    setFixedWidth(200);

    connect(m_list, &QListWidget::currentRowChanged, this, [this](int row) {
        m_deleteBtn->setEnabled(row >= 0);
        emit screenSelected(row);
    });

    connect(m_addQuadBtn, &QPushButton::clicked, this, &ScreenListPanel::addQuadRequested);
    connect(m_addPolyBtn, &QPushButton::clicked, this, &ScreenListPanel::addPolygonRequested);
    connect(m_deleteBtn, &QPushButton::clicked, this, [this]() {
        int row = m_list->currentRow();
        if (row >= 0) emit deleteRequested(row);
    });
}

void ScreenListPanel::refreshList(const std::vector<ScreenShape>& screens, int selectedIndex)
{
    m_list->blockSignals(true);
    m_list->clear();

    for (const auto& s : screens) {
        QString prefix = (s.type == ScreenShape::Quad) ? "[Q] " : "[P] ";
        QString suffix = s.visible ? "" : " (hidden)";
        m_list->addItem(prefix + s.name + suffix);
    }

    if (selectedIndex >= 0 && selectedIndex < m_list->count()) {
        m_list->setCurrentRow(selectedIndex);
    }

    m_deleteBtn->setEnabled(selectedIndex >= 0);
    m_list->blockSignals(false);
}

} // namespace teleport
