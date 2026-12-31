#pragma once

#include <QString>

namespace printedge::services::auth {

struct LoginResult {
    QString token;
    bool isAdmin = false;
    quint64 expiresAtUnix = 0;
};

struct AccountItem {
    QString username;
    bool isAdmin = false;
    quint64 updatedAtUnix = 0;
};

} // namespace printedge::services::auth
