"""Configurable number entities for Limen Vocat (door pulse duration)."""

from __future__ import annotations

from homeassistant.components.number import NumberEntity, NumberMode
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
    async_add_entities([VocatPulseNumber(coordinator)])


class VocatPulseNumber(CoordinatorEntity[VocatCoordinator], NumberEntity):
    _attr_name = "Door Release Pulse"
    _attr_native_unit_of_measurement = "ms"
    _attr_native_min_value = 200
    _attr_native_max_value = 5000
    _attr_native_step = 100
    _attr_mode = NumberMode.BOX

    def __init__(self, coordinator: VocatCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_pulse_ms"

    @property
    def native_value(self) -> float:
        return float(self.coordinator.data.pulse_ms)

    async def async_set_native_value(self, value: float) -> None:
        await self.coordinator.client.send_command({"pulse_ms": int(value)})
        await self.coordinator.async_request_refresh()
