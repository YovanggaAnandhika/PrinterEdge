#pragma once

#include <QLabel>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QWidget>

#include "app/services/auth/services.hpp"
#include "app/ui/pages/accounts/form.hpp"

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

private:
    void openForm(const QString& username, bool isAdmin, bool isEdit);
    void setStatus(const QString& msg, bool isError = false);

    printedge::services::auth::AuthService* authService_ = nullptr;
    QStackedWidget* viewStack_ = nullptr;
    AccountFormPage* formPage_ = nullptr;
    QVBoxLayout* listLayout_ = nullptr;
    QLabel* statusLbl_ = nullptr;
};

} // namespace printedge::ui::pages
