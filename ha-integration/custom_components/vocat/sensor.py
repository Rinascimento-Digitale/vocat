"""Diagnostic sensors for Limen Vocat."""

from __future__ import annotations

from homeassistant.components.sensor import SensorEntity, SensorStateClass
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
    async_add_entities(
        [
            VocatCountSensor(coordinator, "ring_count", "Ring Count", "mdi:bell-ring"),
            VocatCountSensor(coordinator, "open_count", "Door Open Count", "mdi:door-open"),
            VocatRtoRemainingSensor(coordinator),
        ]
    )


class VocatCountSensor(CoordinatorEntity[VocatCoordinator], SensorEntity):
    _attr_state_class = SensorStateClass.TOTAL_INCREASING

    def __init__(self, coordinator: VocatCoordinator, field: str, name: str, icon: str) -> None:
        super().__init__(coordinator)
        self._field = field
        self._attr_name = name
        self._attr_icon = icon
        self._attr_unique_id = f"{coordinator.data.device_id}_{field}"

    @property
    def native_value(self) -> int:
        return int(getattr(self.coordinator.data, self._field))


class VocatRtoRemainingSensor(CoordinatorEntity[VocatCoordinator], SensorEntity):
    _attr_name = "Ring-to-Open Remaining"
    _attr_native_unit_of_measurement = "s"
    _attr_icon = "mdi:timer-outline"

    def __init__(self, coordinator: VocatCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_rto_remaining"

    @property
    def native_value(self) -> int:
        return self.coordinator.data.rto_remaining_s
