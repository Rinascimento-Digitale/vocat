"""Door release button for Limen Vocat."""

from __future__ import annotations

from homeassistant.components.button import ButtonEntity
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
    async_add_entities([VocatOpenDoorButton(coordinator)])


class VocatOpenDoorButton(CoordinatorEntity[VocatCoordinator], ButtonEntity):
    _attr_name = "Open Building Door"
    _attr_icon = "mdi:door-open"

    def __init__(self, coordinator: VocatCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_open_door"

    async def async_press(self) -> None:
        await self.coordinator.client.open_door()
        await self.coordinator.async_request_refresh()
