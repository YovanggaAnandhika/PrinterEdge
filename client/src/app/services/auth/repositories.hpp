#pragma once

#include <QVector>
#include "app/infra/transport/channel.hpp"
#include "app/services/auth/model.hpp"

namespace printedge::services::auth {

class AuthRepository {
public:
    explicit AuthRepository(core::grpcclient::GrpcChannel* channel);

    bool checkUsername(const QString& username, bool& existsOut, QString& errorOut);
    bool login(const QString& username, const QString& password, const QString& clientName, LoginResult& out, QString& errorOut);
    bool verifyToken(const QString& token, bool& validOut, bool& isAdminOut);
    bool changePassword(const QString& currentPw, const QString& newPw, QString& errorOut);
    bool listAccounts(QVector<AccountItem>& out, QString& errorOut);
    bool createAccount(const QString& username, bool isAdmin, const QString& password, QString& errorOut);
    bool deleteAccount(const QString& username, QString& errorOut);

private:
    core::grpcclient::GrpcChannel* channel_ = nullptr;
};

} // namespace printedge::services::auth
