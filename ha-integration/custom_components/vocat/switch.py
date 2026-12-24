"""Switches for Limen Vocat (Ring-to-Open & Fail-Safe Ringer Mute)."""

from __future__ import annotations

from homeassistant.components.switch import SwitchEntity
from homeassistant.config_entries import ConfigEntry
from homeassistant.core import HomeAssistant
from homeassistant.helpers.entity_platform import AddEntitiesCallback
from homeassistant.helpers.update_coordinator import CoordinatorEntity

from .const import DOMAIN
from .coordinator import VocatCoordinator


async def async_setup_entry(
    hass: HomeAssistant, entry: ConfigEntry, async_add_entities: AddEntitiesCallback
) -> None:
    coordinator: VocatCoordinator = hass.data[DOMAIN][entry.entry_id]
    async_add_entities([VocatRtoSwitch(coordinator), VocatMuteSwitch(coordinator)])


class VocatRtoSwitch(CoordinatorEntity[VocatCoordinator], SwitchEntity):
    _attr_name = "Ring-to-Open"
    _attr_icon = "mdi:bell-check"

    def __init__(self, coordinator: VocatCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_rto"

    @property
    def is_on(self) -> bool:
        return self.coordinator.data.rto_enabled

    async def async_turn_on(self, **kwargs) -> None:
        await self.coordinator.client.set_rto(True, window_s=900, single_use=True)
        await self.coordinator.async_request_refresh()

    async def async_turn_off(self, **kwargs) -> None:
        await self.coordinator.client.set_rto(False)
        await self.coordinator.async_request_refresh()


class VocatMuteSwitch(CoordinatorEntity[VocatCoordinator], SwitchEntity):
    _attr_name = "Mute Physical Ringer"
    _attr_icon = "mdi:bell-off"

    def __init__(self, coordinator: VocatCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_mute"

    @property
    def is_on(self) -> bool:
        return self.coordinator.data.mute_ringer

    async def async_turn_on(self, **kwargs) -> None:
        await self.coordinator.client.set_mute(True)
        await self.coordinator.async_request_refresh()

    async def async_turn_off(self, **kwargs) -> None:
        await self.coordinator.client.set_mute(False)
        await self.coordinator.async_request_refresh()
