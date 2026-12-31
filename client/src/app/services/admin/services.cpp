#include "app/services/admin/services.hpp"

namespace printedge::services::admin {

AdminService::AdminService(core::grpcclient::GrpcChannel* channel, QObject* parent)
    : QObject(parent), repo_(channel) {}

bool AdminService::getConfig(ServerConfigData& out, QString& errorOut) {
    return repo_.getConfig(out, errorOut);
}

bool AdminService::updateConfig(const ServerConfigData& cfg, QString& errorOut) {
    return repo_.updateConfig(cfg, errorOut);
}

bool AdminService::kickLock(const QString& printerId, QString& errorOut) {
    return repo_.kickLock(printerId, errorOut);
}

bool AdminService::getDbStatus(DbStatusData& out, QString& errorOut) {
    return repo_.getDbStatus(out, errorOut);
}

bool AdminService::runSeed(bool demo, QString& errorOut) {
    return repo_.runSeed(demo, errorOut);
}

} // namespace printedge::services::admin
