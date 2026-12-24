"""DataUpdateCoordinator for Limen Vocat."""

from __future__ import annotations

from datetime import timedelta
import logging

from homeassistant.core import HomeAssistant
from homeassistant.helpers.update_coordinator import DataUpdateCoordinator, UpdateFailed

from .api import VocatClient, VocatState
from .const import DOMAIN, SCAN_INTERVAL_SECONDS

_LOGGER = logging.getLogger(__name__)


class VocatCoordinator(DataUpdateCoordinator[VocatState]):
    def __init__(self, hass: HomeAssistant, client: VocatClient) -> None:
        super().__init__(
            hass,
            _LOGGER,
            name=DOMAIN,
            update_interval=timedelta(seconds=SCAN_INTERVAL_SECONDS),
        )
        self.client = client

    async def _async_update_data(self) -> VocatState:
        try:
            return await self.client.get_state()
        except Exception as err:
            raise UpdateFailed(f"Failed to poll Vocat device: {err}") from err
