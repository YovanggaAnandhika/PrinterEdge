#include "app/services/admin/repositories.hpp"

namespace printedge::services::admin {

AdminRepository::AdminRepository(core::grpcclient::GrpcChannel* channel) : channel_(channel) {}

bool AdminRepository::getConfig(ServerConfigData& out, QString& errorOut) {
    auto* stub = channel_->adminStub();
    if (!stub) return false;

    ::grpc::ClientContext ctx;
    channel_->attachAuth(ctx);

    printedge::admin::GetConfigRequest req;
    printedge::admin::ServerConfig resp;
    const auto st = stub->GetConfig(&ctx, req, &resp);
    if (!st.ok()) {
        errorOut = QString::fromStdString(st.error_message());
        return false;
    }

    out.serverName = QString::fromStdString(resp.server_name());
    out.idleReleaseSeconds = resp.idle_release_seconds();
    out.rules.clear();
    for (const auto& r : resp.rules()) {
        out.rules.append(PrinterRuleItem{
            QString::fromStdString(r.printer_id()),
            QString::fromStdString(r.alias()),
            r.mode() != printedge::printer::PRINTER_MODE_NETWORK,
        });
    }
    return true;
}

bool AdminRepository::updateConfig(const ServerConfigData& cfg, QString& errorOut) {
    auto* stub = channel_->adminStub();
    if (!stub) return false;

    ::grpc::ClientContext ctx;
    channel_->attachAuth(ctx);

    printedge::admin::UpdateConfigRequest req;
    auto* pb = req.mutable_config();
    pb->set_server_name(cfg.serverName.toStdString());
    pb->set_idle_release_seconds(cfg.idleReleaseSeconds);
    for (const auto& r : cfg.rules) {
        auto* rule = pb->add_rules();
        rule->set_printer_id(r.printerId.toStdString());
        rule->set_alias(r.alias.toStdString());
        rule->set_mode(r.isVirtualUsb ? printedge::printer::PRINTER_MODE_VIRTUAL_USB
                                      : printedge::printer::PRINTER_MODE_NETWORK);
    }

    printedge::admin::UpdateConfigResponse resp;
    const auto st = stub->UpdateConfig(&ctx, req, &resp);
    if (!st.ok()) {
        errorOut = QString::fromStdString(st.error_message());
        return false;
    }
    return resp.ok();
}

bool AdminRepository::kickLock(const QString& printerId, QString& errorOut) {
    auto* stub = channel_->adminStub();
    if (!stub) return false;

    ::grpc::ClientContext ctx;
    channel_->attachAuth(ctx);

    printedge::admin::KickLockRequest req;
    req.set_printer_id(printerId.toStdString());

    printedge::admin::KickLockResponse resp;
    const auto st = stub->KickLock(&ctx, req, &resp);
    if (!st.ok()) {
        errorOut = QString::fromStdString(st.error_message());
        return false;
    }
    return resp.ok();
}

bool AdminRepository::getDbStatus(DbStatusData& out, QString& errorOut) {
    auto* stub = channel_->adminStub();
    if (!stub) return false;

    ::grpc::ClientContext ctx;
    channel_->attachAuth(ctx);

    printedge::admin::GetDbStatusRequest req;
    printedge::admin::DbStatusResponse resp;
    const auto st = stub->GetDbStatus(&ctx, req, &resp);
    if (!st.ok()) {
        errorOut = QString::fromStdString(st.error_message());
        return false;
    }
    out.driver = QString::fromStdString(resp.driver());
    out.migrationsApplied = resp.migrations_applied();
    out.totalLogs = resp.total_logs();
    return true;
}

bool AdminRepository::runSeed(bool demo, QString& errorOut) {
    auto* stub = channel_->adminStub();
    if (!stub) return false;

    ::grpc::ClientContext ctx;
    channel_->attachAuth(ctx);

    printedge::admin::RunSeedRequest req;
    req.set_mode(demo ? printedge::admin::SEED_MODE_DEMO : printedge::admin::SEED_MODE_BASE);
    printedge::admin::RunSeedResponse resp;
    const auto st = stub->RunSeed(&ctx, req, &resp);
    if (!st.ok()) {
        errorOut = QString::fromStdString(st.error_message());
        return false;
    }
    return resp.ok();
}

} // namespace printedge::services::admin
