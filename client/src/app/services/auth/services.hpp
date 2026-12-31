#pragma once

#include <QObject>
#include "app/services/auth/repositories.hpp"

namespace printedge::services::auth {

class AuthService : public QObject {
    Q_OBJECT

public:
    AuthService(core::grpcclient::GrpcChannel* channel, QObject* parent = nullptr);

    void connectTo(const QString& host, quint16 port);
    bool checkUsername(const QString& username, bool& existsOut, QString& errorOut);
    bool login(const QString& username, const QString& password, const QString& clientName, QString& errorOut);
    bool restoreSession(const QString& host, quint16 port, const QString& token, const QString& username);
    bool changePassword(const QString& currentPw, const QString& newPw, QString& errorOut);
    bool listAccounts(QVector<AccountItem>& out, QString& errorOut);
    bool createAccount(const QString& username, bool isAdmin, const QString& password, QString& errorOut);
    bool deleteAccount(const QString& username, QString& errorOut);

    QString username() const { return username_; }
    bool isAdmin() const { return channel_->isAdmin(); }
    bool isLoggedIn() const { return channel_->isLoggedIn(); }

private:
    core::grpcclient::GrpcChannel* channel_ = nullptr;
    AuthRepository repo_;
    QString username_;
};

} // namespace printedge::services::auth
