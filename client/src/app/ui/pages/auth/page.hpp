#pragma once

#include <QLabel>
#include <QLineEdit>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QVector>
#include <QWidget>

#include "app/infra/discovery/scanner.hpp"
#include "app/ui/pages/auth/manual.hpp"
#include "app/ui/pages/auth/seeder.hpp"

namespace printedge::ui::pages {

class AuthPage : public QWidget {
    Q_OBJECT

public:
    explicit AuthPage(QWidget* parent = nullptr);

    void upsertServer(const printedge::core::scan::DiscoveredServer& srv);
    void markServerOffline(const QString& name, quint16 port);
    void resetToConnect();
    void proceedToPinStep();
    void setUsernameError(const QString& message);
    void setPinError(const QString& message);
    void setSeederFeedback(const QString& message, bool isError = false);

signals:
    void scanRequested();
    void checkUsernameRequested(const QString& host, quint16 port, const QString& username);
    void loginRequested(const QString& host, quint16 port, const QString& serverName, const QString& username, const QString& pin);
    void seederRequested(const QString& host, quint16 port, const QString& adminPin, bool demo);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void rebuildServerCards();
    void openManualAdd();
    void goToUsernameStep(const QString& host, quint16 port, const QString& serverName, const QString& label);
    void goToPinStep();
    void submitPin();
    void clearPinBoxes();

    QStackedWidget* stepStack_ = nullptr;

    // Step 0: Server Discovery
    QVector<printedge::core::scan::DiscoveredServer> servers_;
    QString selectedEndpoint_;
    QLabel* countPill_ = nullptr;
    QVBoxLayout* cardsLayout_ = nullptr;
    QLabel* connectStatus_ = nullptr;

    // Step 1: Halaman Username (iPhone-style, tanpa card)
    QString targetHost_;
    quint16 targetPort_ = 50051;
    QString targetServerName_;
    QLineEdit* usernameEdit_ = nullptr;
    QLabel* userErrorLabel_ = nullptr;

    // Step 2: Halaman PIN (iPhone-style, tanpa card)
    QString enteredUsername_;
    QLabel* pinAvatar_ = nullptr;
    QLabel* pinUserLabel_ = nullptr;
    QVector<QLineEdit*> pinBoxes_;
    QLabel* pinErrorLabel_ = nullptr;

    ManualServerStep* manualStep_ = nullptr;
    SeederStep* seederStep_ = nullptr;
};

} // namespace printedge::ui::pages
