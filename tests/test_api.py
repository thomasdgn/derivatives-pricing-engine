from fastapi.testclient import TestClient
from backend.app import app
import pytest

api = TestClient(app)


@pytest.mark.parametrize("kind,keys", [
    ("European", {"bs", "mc", "crr"}),
    ("Digital", {"bs", "mc", "crr"}),
    ("American", {"crr"}),
    ("Asian", {"mc"}),
])
def test_contract(kind, keys):
    body = {"kind": kind, "paths": 1001, "steps": 50}
    result = api.post("/api/price", json=body)
    assert result.status_code == 200
    data = result.json()
    values = data["values"]
    assert values.keys() & {"bs", "crr", "mc"} == keys
    if "mc" in keys:
        assert data["mc"][-1] == [1001, values["mc"]]
        assert values["low"] <= values["mc"] <= values["high"]
        assert len(data["terminal"]) == 1000
    if "crr" in keys:
        assert len(data["nodes"]) == 15
        assert data["nodes"][0][2] == 100
    if kind == "European":
        assert len(data["grid"]) == 11
        iv = api.post("/api/implied", params={"premium": values["bs"]}, json=body)
        assert iv.json()["vol"] == pytest.approx(.2)


def test_invalid():
    assert api.post("/api/price", json={"steps": 100000}).status_code == 422
    assert api.post("/api/implied?premium=101", json={}).status_code == 422
