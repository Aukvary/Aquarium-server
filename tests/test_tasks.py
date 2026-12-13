import grpc
import pytest

import TaskStoreService_pb2 as task_protos


async def test_create_task_unauthenticated(task_client):
    request = task_protos.CreateTaskRequest(
        title='Sample Task',
        description='Desc',
        authorId=1,
        status=task_protos.TaskStatus.PLAN,
    )
    with pytest.raises(grpc.RpcError) as exc_info:
        await task_client.CreateTask(request)
    assert exc_info.value.code() == grpc.StatusCode.UNAUTHENTICATED
