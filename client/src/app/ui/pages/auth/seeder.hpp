#pragma once

#include <QCheckBox>
#include <QLineEdit>
#include <QWidget>

namespace printedge::ui::pages {

class SeederStep : public QWidget {
    Q_OBJECT

public:
    explicit SeederStep(QWidget* parent = nullptr);

    void prepare();

signals:
    void backRequested();
    void seederSubmitted(const QString& adminPin, bool demo);

private:
    void submit();

    QLineEdit* pinEdit_ = nullptr;
    QCheckBox* demoCheck_ = nullptr;
};

} // namespace printedge::ui::pages
