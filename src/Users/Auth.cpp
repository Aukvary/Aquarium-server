#include "./Users.hpp"

#include <stdexcept>
#include <string>
#include <string_view>
#include <userver/ugrpc/server/exceptions.hpp>
#include <utility>

namespace Aquarium::Users {

bool ConstantTimeCompare(
    std::string_view str1,
    std::string_view str2
) noexcept {
    if (str1.size() == str2.size()) {
        return userver::crypto::algorithm::AreStringsEqualConstTime(str1, str2);
    }
    (void)userver::crypto::algorithm::AreStringsEqualConstTime(str2, str2);
    return false;
}

namespace {

void ValidateSingleKey(std::string_view key, std::string_view keyName) {
    if (key.empty()) {
        throw std::invalid_argument(
            std::string(keyName) + " must not be empty"
        );
    }
}

} // namespace

void ValidateStartupKeys(
    std::string_view internalKey,
    std::string_view inviteKey
) {
    ValidateSingleKey(internalKey, "internal-key");
    ValidateSingleKey(inviteKey, "invite-key");
}

void AuthenticationMiddleware::OnCallStart(
    userver::ugrpc::server::MiddlewareCallContext& ctx
) const {
    std::string_view callName = ctx.GetCallName();
    const auto& metadata = ctx.GetServerContext().client_metadata();

    if (callName.ends_with("AddUser")) {
        CheckAddUser(ctx, metadata);
        return;
    }

    CheckUserAuth(ctx, metadata);
}

void AuthenticationMiddleware::CheckAddUser(
    userver::ugrpc::server::MiddlewareCallContext& ctx,
    const auto& metadata
) const {
    auto it = metadata.find("invite-key");
    if (it == metadata.cend()) {
        ctx.SetError(
            ::grpc::Status{
                ::grpc::StatusCode::UNAUTHENTICATED,
                "Missing authorization metadata"
            }
        );
        return;
    }

    std::string_view authHeader(it->second.data(), it->second.size());
    if (!authHeader.starts_with("Invite ")) {
        ctx.SetError(
            ::grpc::Status{
                ::grpc::StatusCode::UNAUTHENTICATED,
                "Invalid authorization format"
            }
        );
        return;
    }

    std::string token(authHeader.substr(7));

    if (!ConstantTimeCompare(token, _inviteKey)) {
        ctx.SetError(
            ::grpc::Status{
                ::grpc::StatusCode::UNAUTHENTICATED, "Invalid or expired token"
            }
        );
        return;
    }
}

void AuthenticationMiddleware::CheckUserAuth(
    userver::ugrpc::server::MiddlewareCallContext& ctx,
    const auto& metadata
) const {
    auto it = metadata.find("authorization");
    if (it == metadata.cend()) {
        ctx.SetError(
            ::grpc::Status{
                ::grpc::StatusCode::UNAUTHENTICATED,
                "Missing authorization metadata"
            }
        );
        return;
    }

    std::string_view authHeader(it->second.data(), it->second.size());
    if (!authHeader.starts_with("Bearer ")) {
        ctx.SetError(
            ::grpc::Status{
                ::grpc::StatusCode::UNAUTHENTICATED,
                "Invalid authorization format"
            }
        );
        return;
    }

    std::string token(authHeader.substr(7));
    if (!_internalKey.empty() && ConstantTimeCompare(token, _internalKey)) {

        UserDbInfo internalUser{
            .id = 0,
            .key = std::string(_internalKey),
            .name = "internal_service",
            .scopes = {"*"},
            .active = true,
            .admin = true
        };
        ctx.GetStorageContext().Emplace(kAuthUser, std::move(internalUser));
        return;
    }

    UserDbInfo user;
    auto snapShot = _authCache.Get();
    const AuthCachePolicy::CacheContainer& users = *snapShot.Get();
    auto user_it = users.find(token);
    if (user_it == users.end()) {
        ctx.SetError(
            ::grpc::Status{
                ::grpc::StatusCode::UNAUTHENTICATED, "Invalid or expired token"
            }
        );
        return;
    }
    user = user_it->second;

    if (!user.active) {
        ctx.SetError(
            ::grpc::Status{
                ::grpc::StatusCode::UNAUTHENTICATED, "User is not active"
            }
        );
        return;
    }

    ctx.GetStorageContext().Emplace(kAuthUser, std::move(user));
}

} // namespace Aquarium::Users
