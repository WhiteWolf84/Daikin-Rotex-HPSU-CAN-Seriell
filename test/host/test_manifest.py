"""Manifest action: the component registers it itself and answers with the manifest as JSON."""

import json

import pytest
from aioesphomeapi import SupportsResponseType, UserServiceArgType

pytestmark = pytest.mark.asyncio

ACTION = "rotex_can_manifest"

# entities of hpsu_host.yaml: stable key -> name given in the YAML
ENTITIES = {
    "mode_of_operating": "Betriebsart",
    "operating_mode": "Betriebsmodus",
    "temperature_antifreeze": "T-Frostschutz",
    "optimized_defrosting": "Abtau-Optimierung",
    "bypass_valve": "BPV",
    "total_electrical_energy": "Elektrische Energie Gesamt",
    "cooling_setpoint_adj": "Kühlen Sollwert Korrektur",
}


async def test_action_is_listed(device):
    service = device._services[ACTION]
    assert service.supports_response == SupportsResponseType.ONLY
    assert [(arg.name, arg.type) for arg in service.args] == [("page", UserServiceArgType.INT)]


async def test_page_0_is_the_manifest(device):
    response = await device.manifest(0)
    assert response.success
    manifest = json.loads(response.response_data)

    assert manifest["id"] == "rotex_hpsu_can"
    assert manifest["language"] == "de"
    assert (manifest["page"], manifest["pages"]) == (0, 1)
    names = {entity["key"]: entity["name"] for entity in manifest["entities"]}
    for key, name in ENTITIES.items():
        assert names.get(key) == name, key


@pytest.mark.parametrize("page", [1, 99, -1])
async def test_page_out_of_range_is_an_error(device, page):
    response = await device.manifest(page)
    assert not response.success
    assert response.error_message == "page out of range"


async def test_call_without_response_is_harmless(device):
    # a client without response support sends no call id: nothing to answer, the action keeps working
    await device.client.execute_service(device._services[ACTION], {"page": 0})
    response = await device.manifest(0)
    assert response.success
