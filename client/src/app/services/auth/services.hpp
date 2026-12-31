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
    bool changePassword(const QString& currentPw, const QString& newPw, bool adminRole, QString& errorOut);

    bool isAdmin() const { return channel_->isAdmin(); }
    bool isLoggedIn() const { return channel_->isLoggedIn(); }

private:
    core::grpcclient::GrpcChannel* channel_ = nullptr;
    AuthRepository repo_;
};

} // namespace printedge::services::auth
