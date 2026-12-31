#pragma once

#include <QFrame>

namespace printedge::ui::components {

class FooterWidget : public QFrame {
    Q_OBJECT

public:
    explicit FooterWidget(QWidget* parent = nullptr);
};

} // namespace printedge::ui::components
