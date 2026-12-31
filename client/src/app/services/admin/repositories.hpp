#pragma once

#include "app/infra/transport/channel.hpp"
#include "app/services/admin/model.hpp"

namespace printedge::services::admin {

class AdminRepository {
public:
    explicit AdminRepository(core::grpcclient::GrpcChannel* channel);

    bool getConfig(ServerConfigData& out, QString& errorOut);
    bool updateConfig(const ServerConfigData& cfg, QString& errorOut);
    bool kickLock(const QString& printerId, QString& errorOut);
    bool getDbStatus(DbStatusData& out, QString& errorOut);
    bool runSeed(bool demo, QString& errorOut);

private:
    core::grpcclient::GrpcChannel* channel_ = nullptr;
};

} // namespace printedge::services::admin
