#pragma once

#include <QLabel>
#include <QSet>
#include <QVBoxLayout>
#include <QVector>
#include <QWidget>

#include "app/services/printer/model.hpp"

namespace printedge::ui::pages {

class PrintersPage : public QWidget {
    Q_OBJECT

public:
    explicit PrintersPage(QWidget* parent = nullptr);

    void setPrinters(const QVector<printedge::services::printer::PrinterItem>& printers);
    void setInstalledPrinters(const QSet<QString>& ids);
    void setServerContext(const QString& serverLabel);
    void setFeedback(const QString& message, bool isError = false);

signals:
    void printerSelected(const printedge::services::printer::PrinterItem& item);
    void attachUsbRequested(const printedge::services::printer::PrinterItem& item);
    void detachUsbRequested(const printedge::services::printer::PrinterItem& item);
    void addNetworkRequested(const printedge::services::printer::PrinterItem& item);
    void testPrintRequested(const printedge::services::printer::PrinterItem& item);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void rebuildCards();

    QVector<printedge::services::printer::PrinterItem> printers_;
    QSet<QString> installedPrinters_;
    QLabel* subLabel_ = nullptr;
    QLabel* feedbackLabel_ = nullptr;
    QVBoxLayout* cardsLayout_ = nullptr;
};

} // namespace printedge::ui::pages
