#include "app/services/auth/repositories.hpp"

namespace printedge::services::auth {

AuthRepository::AuthRepository(core::grpcclient::GrpcChannel* channel) : channel_(channel) {}

bool AuthRepository::checkUsername(const QString& username, bool& existsOut, QString& errorOut) {
    auto* stub = channel_->authStub();
    if (!stub) {
        errorOut = QStringLiteral("Not connected to server");
        return false;
    }

    ::grpc::ClientContext ctx;
    printedge::auth::CheckUsernameRequest req;
    req.set_username(username.toStdString());

    printedge::auth::CheckUsernameResponse resp;
    const auto st = stub->CheckUsername(&ctx, req, &resp);
    if (!st.ok()) {
        errorOut = QString::fromStdString(st.error_message());
        return false;
    }
    existsOut = resp.exists();
    return true;
}

bool AuthRepository::login(const QString& username, const QString& password, const QString& clientName, LoginResult& out, QString& errorOut) {
    auto* stub = channel_->authStub();
    if (!stub) {
        errorOut = QStringLiteral("Not connected to server");
        return false;
    }

    ::grpc::ClientContext ctx;
    printedge::auth::LoginRequest req;
    req.set_username(username.toStdString());
    req.set_password(password.toStdString());
    req.set_client_name(clientName.toStdString());

    printedge::auth::LoginResponse resp;
    const auto st = stub->Login(&ctx, req, &resp);
    if (!st.ok()) {
        errorOut = QString::fromStdString(st.error_message());
        return false;
    }

    out.token = QString::fromStdString(resp.token());
    out.isAdmin = (resp.role() == printedge::auth::ROLE_ADMIN);
    out.expiresAtUnix = resp.expires_at_unix();
    return true;
}

bool AuthRepository::verifyToken(const QString& token, bool& validOut, bool& isAdminOut) {
    validOut = false;
    isAdminOut = false;
    auto* stub = channel_->authStub();
    if (!stub) return false;

    ::grpc::ClientContext ctx;
    printedge::auth::VerifyRequest req;
    req.set_token(token.toStdString());

    printedge::auth::VerifyResponse resp;
    const auto st = stub->Verify(&ctx, req, &resp);
    if (!st.ok()) return false;

    validOut = resp.valid();
    isAdminOut = (resp.role() == printedge::auth::ROLE_ADMIN);
    return true;
}

bool AuthRepository::changePassword(const QString& currentPw, const QString& newPw, QString& errorOut) {
    auto* stub = channel_->authStub();
    if (!stub) return false;

    ::grpc::ClientContext ctx;
    channel_->attachAuth(ctx);

    printedge::auth::ChangePasswordRequest req;
    req.set_current_password(currentPw.toStdString());
    req.set_new_password(newPw.toStdString());

    printedge::auth::ChangePasswordResponse resp;
    const auto st = stub->ChangePassword(&ctx, req, &resp);
    if (!st.ok()) {
        errorOut = QString::fromStdString(st.error_message());
        return false;
    }
    return resp.ok();
}

bool AuthRepository::listAccounts(QVector<AccountItem>& out, QString& errorOut) {
    auto* stub = channel_->authStub();
    if (!stub) return false;

    ::grpc::ClientContext ctx;
    channel_->attachAuth(ctx);

    printedge::auth::ListAccountsRequest req;
    printedge::auth::ListAccountsResponse resp;
    const auto st = stub->ListAccounts(&ctx, req, &resp);
    if (!st.ok()) {
        errorOut = QString::fromStdString(st.error_message());
        return false;
    }

    out.clear();
    for (const auto& a : resp.accounts()) {
        out.append(AccountItem{
            QString::fromStdString(a.username()),
            a.role() == printedge::auth::ROLE_ADMIN,
            a.updated_at_unix(),
        });
    }
    return true;
}

bool AuthRepository::createAccount(const QString& username, bool isAdmin, const QString& password, QString& errorOut) {
    auto* stub = channel_->authStub();
    if (!stub) return false;

    ::grpc::ClientContext ctx;
    channel_->attachAuth(ctx);

    printedge::auth::CreateAccountRequest req;
    req.set_username(username.toStdString());
    req.set_role(isAdmin ? printedge::auth::ROLE_ADMIN : printedge::auth::ROLE_USER);
    req.set_password(password.toStdString());

    printedge::auth::CreateAccountResponse resp;
    const auto st = stub->CreateAccount(&ctx, req, &resp);
    if (!st.ok()) {
        errorOut = QString::fromStdString(st.error_message());
        return false;
    }
    return resp.ok();
}

bool AuthRepository::deleteAccount(const QString& username, QString& errorOut) {
    auto* stub = channel_->authStub();
    if (!stub) return false;

    ::grpc::ClientContext ctx;
    channel_->attachAuth(ctx);

    printedge::auth::DeleteAccountRequest req;
    req.set_username(username.toStdString());

    printedge::auth::DeleteAccountResponse resp;
    const auto st = stub->DeleteAccount(&ctx, req, &resp);
    if (!st.ok()) {
        errorOut = QString::fromStdString(st.error_message());
        return false;
    }
    return resp.ok();
}

} // namespace printedge::services::auth
