#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QListWidget>

namespace printedge::ui::dialogs {

class SeederDialog : public QDialog {
    Q_OBJECT

public:
    explicit SeederDialog(QWidget* parent = nullptr);

    bool isDemoMode() const;
    QString adminPin() const;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    QListWidget* list_ = nullptr;
    QLineEdit* pinEdit_ = nullptr;
};

} // namespace printedge::ui::dialogs
