#pragma once

#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QVector>
#include <QWidget>

#include "app/infra/discovery/scanner.hpp"

namespace printedge::ui::pages {

class ScanPage : public QWidget {
    Q_OBJECT

public:
    explicit ScanPage(QWidget* parent = nullptr);
    void upsertServer(const printedge::core::scan::DiscoveredServer& srv);
    void setError(const QString& message);

signals:
    void scanRequested();
    void connectRequested(const QString& host, quint16 port, const QString& password);

private:
    void rebuildCards();
    void selectEndpoint(const QString& endpoint);

    QVector<printedge::core::scan::DiscoveredServer> servers_;
    QString selectedEndpoint_;

    QVBoxLayout* cardsLayout_ = nullptr;
    QLabel* emptyLabel_ = nullptr;
    QLineEdit* manualEdit_ = nullptr;
    QLineEdit* passwordEdit_ = nullptr;
    QLabel* feedbackLabel_ = nullptr;
};

} // namespace printedge::ui::pages
