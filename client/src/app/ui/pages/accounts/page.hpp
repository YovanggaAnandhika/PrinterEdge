#pragma once

#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QWidget>

#include "app/services/auth/services.hpp"

namespace printedge::ui::pages {

class AccountsPage : public QWidget {
    Q_OBJECT

public:
    AccountsPage(printedge::services::auth::AuthService* authService, QWidget* parent = nullptr);
    void refresh();
    bool isInForm() const { return viewStack_ && viewStack_->currentIndex() == 1; }
    void backToList();

signals:
    void breadcrumbChanged(const QString& text);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    void onAddAccount();
    void onSaveForm();

private:
    void openForm(const QString& username, bool isAdmin, bool isEdit);
    void setStatus(const QString& msg, bool isError = false);

    printedge::services::auth::AuthService* authService_ = nullptr;
    QStackedWidget* viewStack_ = nullptr;
    QVBoxLayout* listLayout_ = nullptr;
    QLabel* statusLbl_ = nullptr;

    QLabel* formTitleLbl_ = nullptr;
    QLabel* formSubLbl_ = nullptr;
    QLineEdit* userEdit_ = nullptr;
    QComboBox* roleCombo_ = nullptr;
    QLineEdit* pinEdit_ = nullptr;
    QLabel* formStatusLbl_ = nullptr;
    bool isEditMode_ = false;
};

} // namespace printedge::ui::pages
