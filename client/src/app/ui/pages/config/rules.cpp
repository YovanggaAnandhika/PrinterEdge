#include "app/ui/pages/config/rules.hpp"
#include "app/ui/theme/icons.hpp"

#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QMenu>
#include <QMouseEvent>
#include <QPushButton>
#include <QScrollArea>

namespace printedge::ui::pages {

ConfigRulesTab::ConfigRulesTab(printedge::services::admin::AdminService* adminService, QWidget* parent)
    : QWidget(parent), adminService_(adminService) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* scroll = new QScrollArea(this);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    auto* content = new QWidget(scroll);
    content->setStyleSheet(QStringLiteral("background-color: #FFFFFF;"));
    layout_ = new QVBoxLayout(content);
    layout_->setContentsMargins(0, 0, 0, 0);
    layout_->setSpacing(0);
    scroll->setWidget(content);
    root->addWidget(scroll);
}

void ConfigRulesTab::setPrinters(const QVector<printedge::services::printer::PrinterItem>& printers) {
    printers_ = printers;
    rebuild();
}

void ConfigRulesTab::kickPrinterLock(const QString& printerId) {
    QString err;
    if (!adminService_->kickLock(printerId, err)) {
        emit statusMessage(err, true);
        return;
    }
    for (auto& p : printers_) {
        if (p.id == printerId) {
            p.locked = false;
            p.lockedBy.clear();
        }
    }
    rebuild();
    emit statusMessage(QStringLiteral("Lock dilepas."), false);
}

void ConfigRulesTab::rebuild() {
    while (layout_->count() > 0) {
        QLayoutItem* item = layout_->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }

    if (printers_.isEmpty()) {
        auto* emptyRow = new QFrame(this);
        emptyRow->setObjectName(QStringLiteral("EmptyRow"));
        emptyRow->setStyleSheet(QStringLiteral("QFrame#EmptyRow { background-color: #FFFFFF; border: none; border-bottom: 2px solid #0F172A; }"));
        auto* lay = new QHBoxLayout(emptyRow);
        lay->setContentsMargins(28, 20, 28, 20);
        auto* empty = new QLabel(QStringLiteral("Tidak ada printer USB."), emptyRow);
        empty->setObjectName(QStringLiteral("CardMeta"));
        lay->addWidget(empty);
        layout_->addWidget(emptyRow);
        layout_->addStretch();
        return;
    }

    auto* headRow = new QFrame(this);
    headRow->setObjectName(QStringLiteral("RuleHead"));
    headRow->setStyleSheet(QStringLiteral(
        "QFrame#RuleHead { background-color: #F5F5F0; border: none; border-bottom: 2px solid #0F172A; }"
        "QFrame#RuleHead QLabel { background: transparent; border: none; }"));
    auto* headLay = new QHBoxLayout(headRow);
    headLay->setContentsMargins(28, 10, 28, 10);
    headLay->setSpacing(12);
    auto* hName = new QLabel(QStringLiteral("PRINTER"), headRow);
    hName->setStyleSheet(QStringLiteral("font-size: 11px; font-weight: 700; color: #64748B; letter-spacing: 0.6px;"));
    auto* hMode = new QLabel(QStringLiteral("MODE"), headRow);
    hMode->setStyleSheet(QStringLiteral("font-size: 11px; font-weight: 700; color: #64748B; letter-spacing: 0.6px;"));
    auto* hLock = new QLabel(QStringLiteral("STATUS LOCK"), headRow);
    hLock->setStyleSheet(QStringLiteral("font-size: 11px; font-weight: 700; color: #64748B; letter-spacing: 0.6px;"));
    hLock->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    headLay->addWidget(hName, 2);
    headLay->addWidget(hMode, 1);
    headLay->addWidget(hLock);
    layout_->addWidget(headRow);

    for (const auto& p : printers_) {
        auto* rowFrame = new QFrame(this);
        rowFrame->setObjectName(QStringLiteral("RuleRow"));
        rowFrame->setCursor(Qt::PointingHandCursor);
        rowFrame->setProperty("printerId", p.id);
        rowFrame->installEventFilter(this);
        rowFrame->setContextMenuPolicy(Qt::CustomContextMenu);
        rowFrame->setStyleSheet(QStringLiteral(
            "QFrame#RuleRow { background-color: #FFFFFF; border: none; border-bottom: 2px solid #0F172A; }"
            "QFrame#RuleRow:hover { background-color: #F8FAFC; }"
            "QFrame#RuleRow QLabel { background: transparent; border: none; }"));

        auto* row = new QHBoxLayout(rowFrame);
        row->setContentsMargins(28, 16, 28, 16);
        row->setSpacing(12);

        const QString displayName = p.alias.isEmpty() ? p.product : p.alias;
        auto* nameCol = new QVBoxLayout();
        nameCol->setSpacing(2);
        auto* nameLbl = new QLabel(displayName, rowFrame);
        nameLbl->setObjectName(QStringLiteral("CardTitle"));
        auto* idLbl = new QLabel(p.id, rowFrame);
        idLbl->setObjectName(QStringLiteral("CardMeta"));
        nameCol->addWidget(nameLbl);
        nameCol->addWidget(idLbl);

        auto* modeLbl = new QLabel(p.isVirtualUsb ? QStringLiteral("Virtual USB") : QStringLiteral("Network"), rowFrame);
        modeLbl->setStyleSheet(QStringLiteral("font-size: 13px; color: #334155; font-weight: 500;"));

        auto* lockLbl = new QLabel(
            p.locked ? QStringLiteral("Terkunci: %1").arg(p.lockedBy) : QStringLiteral("Bebas"), rowFrame);
        lockLbl->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        lockLbl->setStyleSheet(p.locked
            ? QStringLiteral("color: #B45309; font-size: 12px; font-weight: 600;")
            : QStringLiteral("color: #059669; font-size: 12px; font-weight: 600;"));

        row->addLayout(nameCol, 2);
        row->addWidget(modeLbl, 1);
        row->addWidget(lockLbl);

        connect(rowFrame, &QWidget::customContextMenuRequested, this, [this, rowFrame, p](const QPoint& pos) {
            QMenu menu(this);
            menu.setStyleSheet(QStringLiteral(
                "QMenu { background-color: #FFFFFF; border: 2px solid #0F172A; border-radius: 0px; padding: 0px; }"
                "QMenu::item { padding: 10px 20px; color: #0F172A; font-weight: 700; }"
                "QMenu::item:selected { background-color: #0F172A; color: #FFFFFF; }"
                "QMenu::separator { height: 2px; background-color: #0F172A; margin: 0px; }"));
            menu.addAction(QStringLiteral("Lihat Detail Printer"), this, [this, p]() { emit viewPrinterRequested(p); });
            menu.addAction(QStringLiteral("Edit Aturan Printer"), this, [this, p]() { emit editRuleRequested(p); });
            if (p.locked) {
                menu.addSeparator();
                menu.addAction(QStringLiteral("Paksa Lepas Lock (Kick)"), this, [this, id = p.id]() { kickPrinterLock(id); });
            }
            menu.exec(rowFrame->mapToGlobal(pos));
        });

        layout_->addWidget(rowFrame);
    }
    layout_->addStretch();
}

bool ConfigRulesTab::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::MouseButtonDblClick) {
        const auto* me = static_cast<QMouseEvent*>(event);
        if (me->button() == Qt::LeftButton) {
            const QString id = watched->property("printerId").toString();
            for (const auto& p : printers_) {
                if (p.id == id) {
                    emit viewPrinterRequested(p);
                    return true;
                }
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

RuleEditPage::RuleEditPage(QWidget* parent) : QWidget(parent) {
    setStyleSheet(QStringLiteral("background-color: #FFFFFF;"));
    auto* lay = new QVBoxLayout(this);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);

    auto* head = new QFrame(this);
    head->setObjectName(QStringLiteral("RuleEditHead"));
    head->setStyleSheet(QStringLiteral(
        "QFrame#RuleEditHead { background-color: #FFFFFF; border: none; border-bottom: 2px solid #0F172A; }"));
    auto* headLay = new QHBoxLayout(head);
    headLay->setContentsMargins(24, 14, 28, 14);
    headLay->setSpacing(14);

    auto* backBtn = new QPushButton(head);
    backBtn->setFixedSize(36, 36);
    backBtn->setCursor(Qt::PointingHandCursor);
    backBtn->setToolTip(QStringLiteral("Kembali (Esc)"));
    backBtn->setIcon(theme::makeIcon(theme::IconKind::Back));
    backBtn->setIconSize(QSize(16, 16));
    backBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #FFFFFF; border: 2px solid #0F172A; border-radius: 0px; }"
        "QPushButton:hover { background-color: #E2E8F0; }"));
    connect(backBtn, &QPushButton::clicked, this, &RuleEditPage::backRequested);

    auto* titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    auto* title = new QLabel(QStringLiteral("Edit Aturan Printer"), head);
    title->setObjectName(QStringLiteral("CardTitle"));
    auto* sub = new QLabel(QStringLiteral("Atur nama alias dan mode koneksi printer"), head);
    sub->setObjectName(QStringLiteral("CardMeta"));
    titleCol->addWidget(title);
    titleCol->addWidget(sub);
    headLay->addWidget(backBtn);
    headLay->addLayout(titleCol, 1);
    lay->addWidget(head);

    auto addRow = [&](const QString& label, const QString& hint, QWidget* ctrl) {
        auto* rowFrame = new QFrame(this);
        rowFrame->setObjectName(QStringLiteral("SettingRow"));
        rowFrame->setStyleSheet(QStringLiteral(
            "QFrame#SettingRow { background-color: #FFFFFF; border: none; border-bottom: 2px solid #0F172A; }"));
        auto* row = new QHBoxLayout(rowFrame);
        row->setContentsMargins(28, 18, 28, 18);
        row->setSpacing(16);
        auto* left = new QVBoxLayout();
        left->setSpacing(2);
        auto* lbl = new QLabel(label, rowFrame);
        lbl->setObjectName(QStringLiteral("CardTitle"));
        auto* s = new QLabel(hint, rowFrame);
        s->setObjectName(QStringLiteral("CardMeta"));
        left->addWidget(lbl);
        left->addWidget(s);
        row->addLayout(left, 1);
        row->addWidget(ctrl);
        lay->addWidget(rowFrame);
    };

    aliasEdit_ = new QLineEdit(this);
    aliasEdit_->setFixedWidth(260);
    modeCombo_ = new QComboBox(this);
    modeCombo_->setFixedWidth(260);
    modeCombo_->addItems({QStringLiteral("Virtual USB"), QStringLiteral("Network")});

    addRow(QStringLiteral("Alias Printer"), QStringLiteral("Nama tampilan printer di daftar"), aliasEdit_);
    addRow(QStringLiteral("Mode Koneksi"), QStringLiteral("Pilih Virtual USB atau Network"), modeCombo_);
    lay->addStretch();

    statusLbl_ = new QLabel(this);
    statusLbl_->setContentsMargins(28, 10, 28, 10);
    statusLbl_->setVisible(false);
    lay->addWidget(statusLbl_);

    auto* saveBtn = new QPushButton(QStringLiteral("Simpan Aturan"), this);
    saveBtn->setMinimumHeight(48);
    saveBtn->setCursor(Qt::PointingHandCursor);
    saveBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: #0F172A; color: #FFFFFF; border: none; border-top: 2px solid #0F172A; border-radius: 0px; font-size: 14px; font-weight: 900; }"
        "QPushButton:hover { background-color: #1E293B; }"));
    connect(saveBtn, &QPushButton::clicked, this, &RuleEditPage::saveRequested);
    lay->addWidget(saveBtn);
}

void RuleEditPage::open(const printedge::services::printer::PrinterItem& item) {
    printerId_ = item.id;
    aliasEdit_->setText(item.alias.isEmpty() ? item.product : item.alias);
    modeCombo_->setCurrentIndex(item.isVirtualUsb ? 0 : 1);
    statusLbl_->setVisible(false);
}

void RuleEditPage::showError(const QString& msg) {
    statusLbl_->setStyleSheet(QStringLiteral("color: #DC2626; font-size: 12px; background: #FFFFFF; border-top: 1px solid #E2E8F0;"));
    statusLbl_->setText(msg);
    statusLbl_->setVisible(true);
}

} // namespace printedge::ui::pages
