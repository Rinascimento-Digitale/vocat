"""Local HTTP API client for Limen Vocat intercom controllers."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Any

import aiohttp


@dataclass(slots=True)
class VocatState:
    device_id: str
    driver: str
    ringing: bool
    door_opening: bool
    mute_ringer: bool
    rto_enabled: bool
    rto_single_use: bool
    rto_remaining_s: int
    pulse_ms: int
    rto_delay_ms: int
    ring_count: int
    open_count: int
    uptime_s: int

    @classmethod
    def from_dict(cls, data: dict[str, Any]) -> VocatState:
        return cls(
            device_id=str(data.get("device_id", "vocat")),
            driver=str(data.get("driver", "analog_4n")),
            ringing=bool(data.get("ringing", False)),
            door_opening=bool(data.get("door_opening", False)),
            mute_ringer=bool(data.get("mute_ringer", False)),
            rto_enabled=bool(data.get("rto_enabled", False)),
            rto_single_use=bool(data.get("rto_single_use", True)),
            rto_remaining_s=int(data.get("rto_remaining_s", 0)),
            pulse_ms=int(data.get("pulse_ms", 800)),
            rto_delay_ms=int(data.get("rto_delay_ms", 1000)),
            ring_count=int(data.get("ring_count", 0)),
            open_count=int(data.get("open_count", 0)),
            uptime_s=int(data.get("uptime_s", 0)),
        )


class VocatClient:
    """Async HTTP client talking directly to a Vocat device on the local LAN."""

    def __init__(self, host: str, session: aiohttp.ClientSession, port: int = 80) -> None:
        self._base_url = f"http://{host}:{port}"
        self._session = session

    async def get_state(self) -> VocatState:
        async with self._session.get(
            f"{self._base_url}/api/v1/state",
            timeout=aiohttp.ClientTimeout(total=5),
        ) as resp:
            resp.raise_for_status()
            payload = await resp.json()
            return VocatState.from_dict(payload)

    async def send_command(self, command: dict[str, Any]) -> VocatState:
        async with self._session.post(
            f"{self._base_url}/api/v1/command",
            json=command,
            timeout=aiohttp.ClientTimeout(total=5),
        ) as resp:
            resp.raise_for_status()
            payload = await resp.json()
            return VocatState.from_dict(payload)

    async def open_door(self, pulse_ms: int | None = None) -> VocatState:
        cmd: dict[str, Any] = {"open": True}
        if pulse_ms is not None:
            cmd["pulse_ms"] = pulse_ms
        return await self.send_command(cmd)

    async def set_mute(self, mute: bool) -> VocatState:
        return await self.send_command({"mute_ringer": mute})

    async def set_rto(self, enabled: bool, window_s: int = 900, single_use: bool = True) -> VocatState:
        cmd: dict[str, Any] = {"rto_enabled": enabled}
        if enabled:
            cmd["rto_window_s"] = window_s
            cmd["rto_single_use"] = single_use
        return await self.send_command(cmd)
