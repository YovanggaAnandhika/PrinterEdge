#pragma once

#include <QLabel>
#include <QVBoxLayout>
#include <QWidget>

#include "app/services/auth/services.hpp"

namespace printedge::ui::pages {

class AccountsPage : public QWidget {
    Q_OBJECT

public:
    AccountsPage(printedge::services::auth::AuthService* authService, QWidget* parent = nullptr);
    void refresh();

private slots:
    void onAddAccount();

private:
    void setStatus(const QString& msg, bool isError = false);

    printedge::services::auth::AuthService* authService_ = nullptr;
    QVBoxLayout* listLayout_ = nullptr;
    QLabel* statusLbl_ = nullptr;
};

} // namespace printedge::ui::pages
