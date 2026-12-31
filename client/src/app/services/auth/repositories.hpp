#pragma once

#include "app/infra/transport/channel.hpp"
#include "app/services/auth/model.hpp"

namespace printedge::services::auth {

class AuthRepository {
public:
    explicit AuthRepository(core::grpcclient::GrpcChannel* channel);

    bool checkUsername(const QString& username, bool& existsOut, QString& errorOut);
    bool login(const QString& username, const QString& password, const QString& clientName, LoginResult& out, QString& errorOut);
    bool changePassword(const QString& currentPw, const QString& newPw, bool adminRole, QString& errorOut);

private:
    core::grpcclient::GrpcChannel* channel_ = nullptr;
};

} // namespace printedge::services::auth
