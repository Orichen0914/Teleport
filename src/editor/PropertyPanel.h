#pragma once

#include <QWidget>
#include <QLineEdit>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QTableWidget>
#include <QLabel>
#include "core/Types.h"

namespace teleport {

class PropertyPanel : public QWidget {
    Q_OBJECT

public:
    explicit PropertyPanel(QWidget* parent = nullptr);

    void setScreen(ScreenShape* screen);
    void clearScreen();

signals:
    void screenModified();

private:
    void updateFromScreen();
    void applyToScreen();

    ScreenShape* m_screen = nullptr;

    QLabel* m_typeLabel;
    QLineEdit* m_nameEdit;
    QCheckBox* m_visibleCheck;

    // Source region
    QDoubleSpinBox* m_srcX;
    QDoubleSpinBox* m_srcY;
    QDoubleSpinBox* m_srcW;
    QDoubleSpinBox* m_srcH;

    // Vertex table
    QTableWidget* m_vertexTable;

    bool m_updating = false;
};

} // namespace teleport
