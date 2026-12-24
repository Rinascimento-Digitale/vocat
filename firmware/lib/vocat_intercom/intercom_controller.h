#pragma once

#include <cstdint>
#include <string>

namespace vocat {

struct IntercomProfile {
    const char* name;
    uint32_t ring_confirm_ms;   // Continuous/envelope activity required to confirm a ring
    uint32_t ring_hold_ms;      // Envelope hold across 50 Hz AC zero-crossings / electronic pulses
    uint32_t ring_cooldown_ms;  // Minimum gap between distinct ring events
    uint32_t default_pulse_ms;  // Default door-release pulse duration
};

const IntercomProfile* find_profile(const std::string& name);
const IntercomProfile& default_profile();

struct IntercomState {
    std::string driver = "analog_4n";
    bool ringing = false;
    bool door_opening = false;
    bool mute_ringer = false;
    bool rto_enabled = false;
    bool rto_single_use = true;
    uint32_t rto_remaining_s = 0;
    uint32_t pulse_ms = 800;
    uint32_t rto_delay_ms = 1000;
    uint32_t ring_count = 0;
    uint32_t open_count = 0;
    uint32_t last_ring_ms = 0;
    uint32_t last_open_ms = 0;
};

struct OutputSignals {
    bool open_drv = false;  // HIGH = close NO PhotoMOS (release building door)
    bool mute_drv = false;  // HIGH = open NC PhotoMOS (silence physical ringer)
};

class IntercomController {
public:
    static constexpr uint32_t kMinPulseMs = 200;
    static constexpr uint32_t kMaxPulseMs = 5000;
    static constexpr uint32_t kOpenCooldownMs = 2000;
    static constexpr uint32_t kMaxRtoWindowS = 12 * 3600;  // 12 hours
    static constexpr uint32_t kMaxRtoDelayMs = 10000;

    explicit IntercomController(const std::string& profile_name = "analog_4n");

    bool set_profile(const std::string& profile_name);
    void set_pulse_ms(uint32_t pulse_ms);
    void set_rto_delay_ms(uint32_t delay_ms);
    void set_mute(bool mute);
    void arm_rto(uint32_t window_s, bool single_use, uint32_t now_ms);
    void disarm_rto();

    // Request an immediate door release; returns false if already opening or in coil-protection cooldown.
    bool trigger_open(uint32_t now_ms, uint32_t override_pulse_ms = 0);

    // Inject a synthetic ring event (for demo mode or bench diagnostics).
    void simulate_ring(uint32_t now_ms);

    // Periodic tick with raw optocoupler signal (true = active ring voltage detected).
    // Returns true if a new confirmed ring event fired on this tick.
    bool tick(uint32_t now_ms, bool raw_ring_active);

    const IntercomState& state() const { return state_; }
    OutputSignals outputs() const { return outputs_; }

private:
    const IntercomProfile* profile_;
    IntercomState state_;
    OutputSignals outputs_;

    // Ring envelope & debounce tracking
    bool envelope_active_ = false;
    uint32_t envelope_start_ms_ = 0;
    uint32_t last_raw_active_ms_ = 0;
    bool ring_confirmed_in_burst_ = false;
    uint32_t simulated_ring_until_ms_ = 0;

    // Door release timing
    uint32_t open_end_ms_ = 0;
    uint32_t open_cooldown_until_ms_ = 0;

    // Ring-to-Open timing
    uint32_t rto_expires_ms_ = 0;
    bool rto_pending_open_ = false;
    uint32_t rto_trigger_at_ms_ = 0;

    void on_ring_confirmed(uint32_t now_ms);
};

}  // namespace vocat
