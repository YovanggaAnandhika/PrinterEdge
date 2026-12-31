#pragma once

#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QWidget>

#include "app/services/auth/services.hpp"

namespace printedge::ui::pages {

class AccountFormPage : public QWidget {
    Q_OBJECT

public:
    explicit AccountFormPage(printedge::services::auth::AuthService* authService, QWidget* parent = nullptr);

    void open(const QString& username, bool isAdmin, bool isEdit);

signals:
    void backRequested();
    void saved();

private slots:
    void onSave();

private:
    printedge::services::auth::AuthService* authService_ = nullptr;
    QLabel* titleLbl_ = nullptr;
    QLabel* subLbl_ = nullptr;
    QLineEdit* userEdit_ = nullptr;
    QComboBox* roleCombo_ = nullptr;
    QLineEdit* pinEdit_ = nullptr;
    QLabel* statusLbl_ = nullptr;
};

} // namespace printedge::ui::pages
