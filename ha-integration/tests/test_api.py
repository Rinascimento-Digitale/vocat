"""Unit tests for the Vocat Home Assistant local API client."""

from __future__ import annotations

import asyncio
import importlib.util
import sys
from pathlib import Path
from typing import Any

_API_PATH = Path(__file__).resolve().parents[1] / "custom_components" / "vocat" / "api.py"
_SPEC = importlib.util.spec_from_file_location("vocat_api", _API_PATH)
assert _SPEC and _SPEC.loader
_MOD = importlib.util.module_from_spec(_SPEC)
sys.modules["vocat_api"] = _MOD
_SPEC.loader.exec_module(_MOD)
VocatState = _MOD.VocatState
VocatClient = _MOD.VocatClient


class _FakeResponse:
    def __init__(self, payload: dict[str, Any]) -> None:
        self._payload = payload

    def raise_for_status(self) -> None:
        return None

    async def json(self) -> dict[str, Any]:
        return self._payload

    async def __aenter__(self) -> _FakeResponse:
        return self

    async def __aexit__(self, *args: Any) -> None:
        return None


class _FakeSession:
    def __init__(self, payload: dict[str, Any]) -> None:
        self._payload = payload
        self.requests: list[tuple[str, str, dict[str, Any] | None]] = []

    def get(self, url: str, **kwargs: Any) -> _FakeResponse:
        self.requests.append(("GET", url, None))
        return _FakeResponse(self._payload)

    def post(self, url: str, json: dict[str, Any] | None = None, **kwargs: Any) -> _FakeResponse:
        self.requests.append(("POST", url, json))
        return _FakeResponse(self._payload)


def test_vocat_state_parsing() -> None:
    raw = {
        "device_id": "vocat-a41c",
        "driver": "analog_4n",
        "ringing": True,
        "door_opening": False,
        "mute_ringer": True,
        "rto_enabled": True,
        "rto_single_use": True,
        "rto_remaining_s": 842,
        "pulse_ms": 800,
        "rto_delay_ms": 1000,
        "ring_count": 4,
        "open_count": 2,
        "uptime_s": 3600,
    }
    st = VocatState.from_dict(raw)
    assert st.device_id == "vocat-a41c"
    assert st.driver == "analog_4n"
    assert st.ringing is True
    assert st.mute_ringer is True
    assert st.rto_enabled is True
    assert st.rto_remaining_s == 842
    assert st.ring_count == 4
    assert st.open_count == 2


def test_vocat_client_commands() -> None:
    sample = {
        "device_id": "vocat-a41c",
        "driver": "electronic_1n",
        "ringing": False,
        "door_opening": True,
        "mute_ringer": False,
        "rto_enabled": True,
        "rto_single_use": True,
        "rto_remaining_s": 900,
        "pulse_ms": 900,
        "rto_delay_ms": 1000,
        "ring_count": 1,
        "open_count": 1,
        "uptime_s": 120,
    }
    session = _FakeSession(sample)
    client = VocatClient("192.168.1.77", session, port=80)

    st = asyncio.run(client.get_state())
    assert st.driver == "electronic_1n"
    assert session.requests[0] == ("GET", "http://192.168.1.77:80/api/v1/state", None)

    asyncio.run(client.open_door(pulse_ms=1000))
    assert session.requests[1] == (
        "POST",
        "http://192.168.1.77:80/api/v1/command",
        {"open": True, "pulse_ms": 1000},
    )

    asyncio.run(client.set_rto(True, window_s=600, single_use=False))
    assert session.requests[2] == (
        "POST",
        "http://192.168.1.77:80/api/v1/command",
        {"rto_enabled": True, "rto_window_s": 600, "rto_single_use": False},
    )

    asyncio.run(client.set_mute(True))
    assert session.requests[3] == (
        "POST",
        "http://192.168.1.77:80/api/v1/command",
        {"mute_ringer": True},
    )
