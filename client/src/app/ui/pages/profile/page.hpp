#pragma once

#include <QLabel>
#include <QLineEdit>
#include <QWidget>

#include "app/services/auth/services.hpp"

namespace printedge::ui::pages {

class ProfilePage : public QWidget {
    Q_OBJECT

public:
    ProfilePage(printedge::services::auth::AuthService* authService, QWidget* parent = nullptr);
    void refresh();

private slots:
    void onSavePin();

private:
    printedge::services::auth::AuthService* authService_ = nullptr;
    QLabel* avatarLbl_ = nullptr;
    QLabel* usernameLbl_ = nullptr;
    QLabel* roleLbl_ = nullptr;
    QLineEdit* curPinEdit_ = nullptr;
    QLineEdit* newPinEdit_ = nullptr;
    QLabel* statusLbl_ = nullptr;
};

} // namespace printedge::ui::pages
