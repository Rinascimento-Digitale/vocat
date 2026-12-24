#include <unity.h>
#include "intercom_controller.h"

using vocat::IntercomController;

void test_analog_4n_ac_envelope_debounces_zero_crossings() {
    IntercomController ctrl("analog_4n");
    // Simulate 50 Hz AC buzzer: pulses every 10 ms (active 5 ms, off 5 ms) for 100 ms
    bool fired = false;
    for (uint32_t t = 0; t <= 120; t += 5) {
        bool raw = ((t / 5) % 2) == 0;
        if (ctrl.tick(t, raw)) {
            fired = true;
        }
    }
    TEST_ASSERT_TRUE(fired);
    TEST_ASSERT_TRUE(ctrl.state().ringing);
    TEST_ASSERT_EQUAL_UINT32(1, ctrl.state().ring_count);

    // After ring stops and hold window (180 ms) elapses, ringing clears
    ctrl.tick(400, false);
    TEST_ASSERT_FALSE(ctrl.state().ringing);
}

void test_short_glitch_ignored() {
    IntercomController ctrl("analog_4n");
    TEST_ASSERT_FALSE(ctrl.tick(10, true));
    TEST_ASSERT_FALSE(ctrl.tick(25, true));
    TEST_ASSERT_FALSE(ctrl.tick(30, false));
    TEST_ASSERT_FALSE(ctrl.tick(250, false));
    TEST_ASSERT_EQUAL_UINT32(0, ctrl.state().ring_count);
    TEST_ASSERT_FALSE(ctrl.state().ringing);
}

void test_door_release_clamp_and_coil_cooldown() {
    IntercomController ctrl("analog_4n");
    ctrl.set_pulse_ms(99999);  // Clamped to 5000 ms
    TEST_ASSERT_EQUAL_UINT32(5000, ctrl.state().pulse_ms);

    ctrl.set_pulse_ms(50);  // Clamped to 200 ms
    TEST_ASSERT_EQUAL_UINT32(200, ctrl.state().pulse_ms);

    TEST_ASSERT_TRUE(ctrl.trigger_open(1000, 600));
    TEST_ASSERT_TRUE(ctrl.state().door_opening);
    TEST_ASSERT_TRUE(ctrl.outputs().open_drv);

    // Reject overlapping open request
    TEST_ASSERT_FALSE(ctrl.trigger_open(1200));

    // Pulse ends at t = 1600
    ctrl.tick(1600, false);
    TEST_ASSERT_FALSE(ctrl.state().door_opening);
    TEST_ASSERT_FALSE(ctrl.outputs().open_drv);

    // Coil-protection cooldown active until 1600 + 2000 = 3600
    TEST_ASSERT_FALSE(ctrl.trigger_open(2500));
    TEST_ASSERT_TRUE(ctrl.trigger_open(3600));
    TEST_ASSERT_EQUAL_UINT32(2, ctrl.state().open_count);
}

void test_ring_to_open_single_use_and_delay() {
    IntercomController ctrl("electronic_1n");
    ctrl.set_rto_delay_ms(500);
    ctrl.arm_rto(600, true, 1000);
    TEST_ASSERT_TRUE(ctrl.state().rto_enabled);
    TEST_ASSERT_EQUAL_UINT32(600, ctrl.state().rto_remaining_s);

    // Electronic ring confirmed after 25 ms
    ctrl.tick(1100, true);
    TEST_ASSERT_TRUE(ctrl.tick(1130, true));
    TEST_ASSERT_EQUAL_UINT32(1, ctrl.state().ring_count);
    TEST_ASSERT_FALSE(ctrl.state().door_opening);

    // Still waiting for 500 ms RTO delay
    ctrl.tick(1500, false);
    TEST_ASSERT_FALSE(ctrl.state().door_opening);

    // At 1130 + 500 = 1630, door opens and single-use RTO disarms
    ctrl.tick(1630, false);
    TEST_ASSERT_TRUE(ctrl.state().door_opening);
    TEST_ASSERT_TRUE(ctrl.outputs().open_drv);
    TEST_ASSERT_FALSE(ctrl.state().rto_enabled);
    TEST_ASSERT_EQUAL_UINT32(1, ctrl.state().open_count);
}

void test_rto_window_expires() {
    IntercomController ctrl("generic_dry");
    ctrl.arm_rto(10, false, 1000);
    ctrl.tick(6000, false);
    TEST_ASSERT_TRUE(ctrl.state().rto_enabled);
    TEST_ASSERT_EQUAL_UINT32(5, ctrl.state().rto_remaining_s);

    ctrl.tick(11000, false);
    TEST_ASSERT_FALSE(ctrl.state().rto_enabled);
    TEST_ASSERT_EQUAL_UINT32(0, ctrl.state().rto_remaining_s);
}

void test_fail_safe_mute_and_simulate_ring() {
    IntercomController ctrl("demo");
    TEST_ASSERT_FALSE(ctrl.outputs().mute_drv);
    ctrl.set_mute(true);
    TEST_ASSERT_TRUE(ctrl.state().mute_ringer);
    TEST_ASSERT_TRUE(ctrl.outputs().mute_drv);

    ctrl.simulate_ring(100);
    ctrl.tick(100, false);
    TEST_ASSERT_TRUE(ctrl.tick(125, false));
    TEST_ASSERT_EQUAL_UINT32(1, ctrl.state().ring_count);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_analog_4n_ac_envelope_debounces_zero_crossings);
    RUN_TEST(test_short_glitch_ignored);
    RUN_TEST(test_door_release_clamp_and_coil_cooldown);
    RUN_TEST(test_ring_to_open_single_use_and_delay);
    RUN_TEST(test_rto_window_expires);
    RUN_TEST(test_fail_safe_mute_and_simulate_ring);
    return UNITY_END();
}
