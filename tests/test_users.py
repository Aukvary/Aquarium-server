import grpc
import pytest

import UserStoreService_pb2 as user_protos


async def test_get_all_unauthenticated(user_client):
    request = user_protos.GetAllUsersRequest()
    with pytest.raises(grpc.RpcError) as exc_info:
        await user_client.GetAll(request)
    assert exc_info.value.code() == grpc.StatusCode.UNAUTHENTICATED
