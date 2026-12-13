#include <Users.hpp>
#include <userver/utest/utest.hpp>

UTEST(UserStoreUnitTests, FindUserById_EmptyContainer) {
    Aquarium::Users::AuthCachePolicy::CacheContainer users;
    const auto* result = Aquarium::Users::FindUserById(users, 1);
    EXPECT_EQ(result, nullptr);
}
