#pragma once

#include <QGridLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <QVector>
#include <QWidget>

#include "app/services/printer/model.hpp"

namespace printedge::ui::pages {

class PrinterDetailPage : public QWidget {
    Q_OBJECT

public:
    explicit PrinterDetailPage(QWidget* parent = nullptr);

    void setPrinter(const printedge::services::printer::PrinterItem& printer);
    void setInstalled(bool installed);
    void setHardwareStatus(const printedge::services::printer::HardwareStatusItem& status);
    void setPdfOutputs(const QVector<printedge::services::printer::PdfOutputItem>& files);
    QString currentPrinterId() const { return printer_.id; }
    void setFeedback(const QString& message, bool isError = false);

signals:
    void backRequested();
    void attachUsbRequested(const printedge::services::printer::PrinterItem& item);
    void detachUsbRequested(const printedge::services::printer::PrinterItem& item);
    void addNetworkRequested(const printedge::services::printer::PrinterItem& item);
    void testPrintRequested(const printedge::services::printer::PrinterItem& item);
    void refreshHardwareRequested(const QString& printerId);
    void downloadPdfRequested(const QString& filename);

private:
    void rebuildContent();

    printedge::services::printer::PrinterItem printer_;
    bool installed_ = false;
    QString hardwareSummary_ = QStringLiteral("Memeriksa...");
    QVector<printedge::services::printer::PdfOutputItem> pdfFiles_;
    QLabel* titleLabel_ = nullptr;
    QLabel* subLabel_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QGridLayout* metaGrid_ = nullptr;
    QGridLayout* actionsGrid_ = nullptr;
    QWidget* pdfSection_ = nullptr;
    QVBoxLayout* pdfLayout_ = nullptr;
    QLabel* feedbackLabel_ = nullptr;
};

} // namespace printedge::ui::pages
