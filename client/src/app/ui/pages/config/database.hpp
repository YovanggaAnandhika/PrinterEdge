#pragma once

#include <QLabel>
#include <QVBoxLayout>
#include <QWidget>

#include "app/services/admin/services.hpp"
#include "app/services/logs/services.hpp"

namespace printedge::ui::pages {

class ConfigDatabaseTab : public QWidget {
    Q_OBJECT

public:
    ConfigDatabaseTab(printedge::services::logs::LogService* logService,
                      printedge::services::admin::AdminService* adminService,
                      QWidget* parent = nullptr);

    void refresh();

signals:
    void statusMessage(const QString& msg, bool isError);

private slots:
    void onRunSeed();

private:
    printedge::services::logs::LogService* logService_ = nullptr;
    printedge::services::admin::AdminService* adminService_ = nullptr;
    QLabel* driverLbl_ = nullptr;
    QLabel* migLbl_ = nullptr;
    QLabel* logLbl_ = nullptr;
    QVBoxLayout* logsLayout_ = nullptr;
};

} // namespace printedge::ui::pages
