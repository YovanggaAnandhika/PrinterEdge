#pragma once

#include <QObject>
#include "app/services/admin/repositories.hpp"

namespace printedge::services::admin {

class AdminService : public QObject {
    Q_OBJECT

public:
    AdminService(core::grpcclient::GrpcChannel* channel, QObject* parent = nullptr);

    bool getConfig(ServerConfigData& out, QString& errorOut);
    bool updateConfig(const ServerConfigData& cfg, QString& errorOut);
    bool kickLock(const QString& printerId, QString& errorOut);
    bool getDbStatus(DbStatusData& out, QString& errorOut);
    bool runSeed(bool demo, QString& errorOut);

private:
    AdminRepository repo_;
};

} // namespace printedge::services::admin
