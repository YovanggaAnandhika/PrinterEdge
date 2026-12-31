#include "app/services/auth/services.hpp"

namespace printedge::services::auth {

AuthService::AuthService(core::grpcclient::GrpcChannel* channel, QObject* parent)
    : QObject(parent), channel_(channel), repo_(channel) {}

void AuthService::connectTo(const QString& host, quint16 port) {
    channel_->connectTo(host, port);
}

bool AuthService::checkUsername(const QString& username, bool& existsOut, QString& errorOut) {
    return repo_.checkUsername(username, existsOut, errorOut);
}

bool AuthService::login(const QString& username, const QString& password, const QString& clientName, QString& errorOut) {
    LoginResult res;
    if (!repo_.login(username, password, clientName, res, errorOut)) {
        return false;
    }
    channel_->setSession(res.token, res.isAdmin);
    return true;
}

bool AuthService::changePassword(const QString& currentPw, const QString& newPw, bool adminRole, QString& errorOut) {
    return repo_.changePassword(currentPw, newPw, adminRole, errorOut);
}

} // namespace printedge::services::auth
