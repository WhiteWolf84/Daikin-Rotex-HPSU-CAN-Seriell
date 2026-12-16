"""Handling of unexpected frames and values from the bus."""

import pytest

from conftest import UNKNOWN

pytestmark = pytest.mark.asyncio

ANTIFREEZE = "T-Frostschutz"
STATE = "Betriebsart"
BPV = "BPV"
ENERGY = "Elektrische Energie Gesamt"

ANTIFREEZE_KEY = "FA 0A 00"
STATE_KEY = "FA C0 F6"
BPV_KEY = "FA C0 FB"
READ_BPV = "31 00 FA C0 FB 00 00"
ENERGY_KEY = "FA C2 FA"
READ_ENERGY = "31 00 FA C2 FA 00 00"
HPSU_RESPONSE_ID = 0x180


async def test_short_frame_is_ignored(device):
    await device.wait_state(ANTIFREEZE, "Aus")
    start = len(device.log)

    # an antifreeze response one byte short: the 7th byte would be read beyond the frame
    await device.send_frame(HPSU_RESPONSE_ID, "D2 00 FA 0A 00 00")
    # frames are handled in order: once the RoCon frame is seen, the short one was handled before
    await device.rocon_set(ANTIFREEZE_KEY, "FF D8")
    await device.wait_state(ANTIFREEZE, "-4 °C")

    # both frames may be handled in the same loop, so the API reports only the last state: check the log
    # (regular reads answer FF 60 / FF D8, only the short frame starts with 00 00)
    handled = [line for line in device.log[start:] if f"{ANTIFREEZE}<" in line and "data<D2 00 FA 0A 00 00" in line]
    assert handled == []


async def test_extended_id_frame_is_ignored(device):
    # The HPSU uses standard (11 bit) ids: a frame with an extended (29 bit) id is not for the component,
    # even with the id and the bytes of a valid response
    await device.wait_state(ANTIFREEZE, "Aus")
    start = len(device.log)
    frame = "D2 00 FA 0A 00 00 00"  # antifreeze 0 °C: regular reads answer FF 60 / FF D8, never 00 00

    def handled() -> list[str]:
        return [line for line in device.log[start:] if f"{ANTIFREEZE}<" in line and f"data<{frame}" in line]

    await device.send_frame(HPSU_RESPONSE_ID, frame, extended=True)
    # frames are handled in order: once the RoCon frame is seen, the extended one was handled before
    await device.rocon_set(ANTIFREEZE_KEY, "FF D8")
    await device.wait_state(ANTIFREEZE, "-4 °C")
    assert handled() == []

    # counter-check: the same frame with a standard id is handled
    await device.send_frame(HPSU_RESPONSE_ID, frame)
    await device.wait_for(lambda: handled() != [], "standard id frame handled")


async def test_value_outside_range_starting_at_zero_is_unknown(device):
    await device.wait_state(BPV, "50.0")

    # 65535 %, outside [0, 100]: out of range means "no value", not "keep the last one"
    await device.hpsu_set(BPV_KEY, "FF FF")
    await device.wait_state(BPV, UNKNOWN)
    assert (BPV, "65535.0") not in device.history

    await device.hpsu_set(BPV_KEY, "00 32")  # back in range
    await device.wait_state(BPV, "50.0")


async def test_idle_loop_does_not_flood_the_log(device):
    # hpsu_host.yaml has neither the regulated supply setpoint nor tv/tr (temperature spread)
    await device.wait_state(BPV, "50.0")
    start = len(device.log)
    await device.wait_reads(device.mark(), READ_BPV)

    window = device.log[start:]
    assert not [line for line in window if "Entity not found" in line]
    assert not [line for line in window if "PID|" in line]  # Utils::log("PID", ...) -> "PID|millis: ..."


async def test_update_of_unconfigured_entity_is_skipped(device):
    # a change of Betriebsart updates thermal_power, which hpsu_host.yaml does not have
    # (nor flow_rate, tv, tr): nothing to calculate, nothing to report
    await device.wait_state(STATE, "Heizen")
    start = len(device.log)

    await device.hpsu_set(STATE_KEY, "00 04")  # heating -> hot water
    await device.wait_state(STATE, "Warmwasserbereitung")
    await device.wait_reads(device.mark(), READ_BPV)

    assert not [line for line in device.log[start:] if "[E]" in line]


async def test_no_value_is_unknown_not_a_number(device):
    # issue #153: an HPSU that does not measure the electrical energy always sends 0x8000
    start = len(device.log)
    await device.wait_reads(device.mark(), READ_ENERGY)
    assert device.states.get(ENERGY, UNKNOWN) == UNKNOWN
    assert not [line for line in device.log[start:] if "[E]" in line]

    await device.hpsu_set(ENERGY_KEY, "01 2C")  # a measured value: 300 kWh
    await device.wait_state(ENERGY, "300.0")

    # no value again: the sentinel is skipped, the last measured value stays
    await device.hpsu_set(ENERGY_KEY, "80 00")
    await device.wait_reads(device.mark(), READ_ENERGY)
    assert device.states[ENERGY] == "300.0"
    assert (ENERGY, "32768.0") not in device.history


async def test_unknown_value_shows_raw_key(device):
    await device.wait_state(STATE, "Heizen")

    await device.hpsu_set(STATE_KEY, "00 63")  # no option for 0x63

    await device.wait_state(STATE, "INVALID<0x0063>")
