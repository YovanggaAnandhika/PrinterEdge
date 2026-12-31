#pragma once

#include <QLabel>
#include <QLineEdit>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QVector>
#include <QWidget>

#include "app/infra/discovery/scanner.hpp"

namespace printedge::ui::pages {

class AuthPage : public QWidget {
    Q_OBJECT

public:
    explicit AuthPage(QWidget* parent = nullptr);

    void upsertServer(const printedge::core::scan::DiscoveredServer& srv);
    void resetToConnect();
    void setPinError(const QString& message);
    void setSeederFeedback(const QString& message, bool isError = false);

signals:
    void scanRequested();
    void loginRequested(const QString& host, quint16 port, const QString& pin);
    void seederRequested(const QString& host, quint16 port, const QString& adminPin, bool demo);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void rebuildServerCards();
    void openManualAdd();
    void goToPinStep(const QString& host, quint16 port, const QString& label);
    void submitPin();
    void clearPinBoxes();

    QStackedWidget* stepStack_ = nullptr;

    // Step 0: Header + Modern Server List
    QVector<printedge::core::scan::DiscoveredServer> servers_;
    QString selectedEndpoint_;
    QLabel* countPill_ = nullptr;
    QVBoxLayout* cardsLayout_ = nullptr;
    QLabel* connectStatus_ = nullptr;

    // Step 1: Halaman PIN
    QString targetHost_;
    quint16 targetPort_ = 50051;
    QLabel* pinTargetLabel_ = nullptr;
    QVector<QLineEdit*> pinBoxes_;
    QLabel* pinErrorLabel_ = nullptr;
};

} // namespace printedge::ui::pages
