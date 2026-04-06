#pragma once

#include <QWidget>
#include <QListWidget>
#include <QPushButton>
#include "core/Types.h"

namespace teleport {

class ScreenListPanel : public QWidget {
    Q_OBJECT

public:
    explicit ScreenListPanel(QWidget* parent = nullptr);

    void refreshList(const std::vector<ScreenShape>& screens, int selectedIndex);

signals:
    void screenSelected(int index);
    void addQuadRequested();
    void addPolygonRequested();
    void deleteRequested(int index);

private:
    QListWidget* m_list;
    QPushButton* m_addQuadBtn;
    QPushButton* m_addPolyBtn;
    QPushButton* m_deleteBtn;
};

} // namespace teleport
