#include <TaskStore.hpp>
#include <userver/ugrpc/server/exceptions.hpp>
#include <userver/utest/utest.hpp>

UTEST(TaskValidationTests, ValidateCreateTaskRequest_EmptyTitle) {
    aquarium::api::CreateTaskRequest req;
    req.set_title("");
    req.set_authorid(1);
    req.set_status(aquarium::api::TaskStatus::PLAN);

    UEXPECT_THROW(
        Aquarium::Tasks::ValidateCreateTaskRequest(req),
        userver::ugrpc::server::ErrorWithStatus
    );
}
