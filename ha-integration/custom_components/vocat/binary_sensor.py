"""Binary sensors for Limen Vocat (intercom ringing & door release active)."""

from __future__ import annotations

from homeassistant.components.binary_sensor import (
    BinarySensorDeviceClass,
    BinarySensorEntity,
)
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
    async_add_entities([VocatRingingSensor(coordinator), VocatDoorOpeningSensor(coordinator)])


class VocatRingingSensor(CoordinatorEntity[VocatCoordinator], BinarySensorEntity):
    _attr_device_class = BinarySensorDeviceClass.SOUND
    _attr_name = "Intercom Ringing"

    def __init__(self, coordinator: VocatCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_ringing"

    @property
    def is_on(self) -> bool:
        return self.coordinator.data.ringing


class VocatDoorOpeningSensor(CoordinatorEntity[VocatCoordinator], BinarySensorEntity):
    _attr_device_class = BinarySensorDeviceClass.DOOR
    _attr_name = "Door Release Active"

    def __init__(self, coordinator: VocatCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_door_opening"

    @property
    def is_on(self) -> bool:
        return self.coordinator.data.door_opening
