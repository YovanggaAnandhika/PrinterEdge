#include "app/services/auth/services.hpp"

namespace printedge::services::auth {

AuthService::AuthService(core::grpcclient::GrpcChannel* channel, QObject* parent)
    : QObject(parent), channel_(channel), repo_(channel) {}

void AuthService::connectTo(const QString& host, quint16 port) {
    channel_->connectTo(host, port);
}

bool AuthService::login(const QString& password, const QString& clientName, QString& errorOut) {
    LoginResult res;
    if (!repo_.login(password, clientName, res, errorOut)) {
        return false;
    }
    channel_->setSession(res.token, res.isAdmin);
    return true;
}

bool AuthService::changePassword(const QString& currentPw, const QString& newPw, bool adminRole, QString& errorOut) {
    return repo_.changePassword(currentPw, newPw, adminRole, errorOut);
}

} // namespace printedge::services::auth
