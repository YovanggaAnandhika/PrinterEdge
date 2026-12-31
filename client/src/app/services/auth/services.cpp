#include "app/services/auth/services.hpp"

namespace printedge::services::auth {

AuthService::AuthService(core::grpcclient::GrpcChannel* channel, QObject* parent)
    : QObject(parent), channel_(channel), repo_(channel) {}

void AuthService::connectTo(const QString& host, quint16 port) {
    username_.clear();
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
    username_ = username.trimmed();
    channel_->setSession(res.token, res.isAdmin);
    return true;
}

bool AuthService::restoreSession(const QString& host, quint16 port, const QString& token, const QString& username) {
    channel_->connectTo(host, port);
    bool valid = false;
    bool isAdmin = false;
    if (!repo_.verifyToken(token, valid, isAdmin) || !valid) {
        return false;
    }
    username_ = username.trimmed();
    channel_->setSession(token, isAdmin);
    return true;
}

bool AuthService::changePassword(const QString& currentPw, const QString& newPw, QString& errorOut) {
    return repo_.changePassword(currentPw, newPw, errorOut);
}

bool AuthService::listAccounts(QVector<AccountItem>& out, QString& errorOut) {
    return repo_.listAccounts(out, errorOut);
}

bool AuthService::createAccount(const QString& username, bool isAdmin, const QString& password, QString& errorOut) {
    return repo_.createAccount(username, isAdmin, password, errorOut);
}

bool AuthService::deleteAccount(const QString& username, QString& errorOut) {
    return repo_.deleteAccount(username, errorOut);
}

} // namespace printedge::services::auth
