#include "intercom_controller.h"

#include <algorithm>

namespace vocat {

namespace {

constexpr IntercomProfile kProfiles[] = {
    // Classic 4+n AC 12V buzzer (Urmet 1130, Bticino Terraneo 600, Elvox 620R, Comelit, Farfisa)
    {"analog_4n", 60, 180, 1500, 800},
    // Electronic call / 1+n pulsed tone (Urmet 1133/15, Elvox Giotto, Comelit Style)
    {"electronic_1n", 25, 300, 1500, 900},
    // Generic dry contact or DC doorbell
    {"generic_dry", 40, 150, 1000, 700},
    // Software demo profile
    {"demo", 20, 120, 1000, 800},
};

bool elapsed_reached(uint32_t now_ms, uint32_t target_ms) {
    return static_cast<int32_t>(now_ms - target_ms) >= 0;
}

}  // namespace

const IntercomProfile* find_profile(const std::string& name) {
    for (const auto& p : kProfiles) {
        if (name == p.name) {
            return &p;
        }
    }
    return nullptr;
}

const IntercomProfile& default_profile() {
    return kProfiles[0];
}

IntercomController::IntercomController(const std::string& profile_name)
    : profile_(find_profile(profile_name)) {
    if (!profile_) {
        profile_ = &default_profile();
    }
    state_.driver = profile_->name;
    state_.pulse_ms = profile_->default_pulse_ms;
}

bool IntercomController::set_profile(const std::string& profile_name) {
    const auto* p = find_profile(profile_name);
    if (!p) {
        return false;
    }
    profile_ = p;
    state_.driver = p->name;
    return true;
}

void IntercomController::set_pulse_ms(uint32_t pulse_ms) {
    state_.pulse_ms = std::clamp(pulse_ms, kMinPulseMs, kMaxPulseMs);
}

void IntercomController::set_rto_delay_ms(uint32_t delay_ms) {
    state_.rto_delay_ms = std::min(delay_ms, kMaxRtoDelayMs);
}

void IntercomController::set_mute(bool mute) {
    state_.mute_ringer = mute;
    outputs_.mute_drv = mute;
}

void IntercomController::arm_rto(uint32_t window_s, bool single_use, uint32_t now_ms) {
    if (window_s == 0) {
        disarm_rto();
        return;
    }
    uint32_t clamped_s = std::min(window_s, kMaxRtoWindowS);
    state_.rto_enabled = true;
    state_.rto_single_use = single_use;
    state_.rto_remaining_s = clamped_s;
    rto_expires_ms_ = now_ms + clamped_s * 1000U;
}

void IntercomController::disarm_rto() {
    state_.rto_enabled = false;
    state_.rto_remaining_s = 0;
    rto_pending_open_ = false;
}

bool IntercomController::trigger_open(uint32_t now_ms, uint32_t override_pulse_ms) {
    if (state_.door_opening) {
        return false;
    }
    if (state_.open_count > 0 && !elapsed_reached(now_ms, open_cooldown_until_ms_)) {
        return false;
    }
    uint32_t dur = override_pulse_ms > 0
                       ? std::clamp(override_pulse_ms, kMinPulseMs, kMaxPulseMs)
                       : state_.pulse_ms;
    state_.door_opening = true;
    state_.open_count++;
    state_.last_open_ms = now_ms;
    open_end_ms_ = now_ms + dur;
    open_cooldown_until_ms_ = open_end_ms_ + kOpenCooldownMs;
    outputs_.open_drv = true;
    return true;
}

void IntercomController::simulate_ring(uint32_t now_ms) {
    simulated_ring_until_ms_ = now_ms + profile_->ring_confirm_ms + 200U;
}

void IntercomController::on_ring_confirmed(uint32_t now_ms) {
    state_.ring_count++;
    state_.last_ring_ms = now_ms;
    if (state_.rto_enabled && !rto_pending_open_) {
        rto_pending_open_ = true;
        rto_trigger_at_ms_ = now_ms + state_.rto_delay_ms;
    }
}

bool IntercomController::tick(uint32_t now_ms, bool raw_ring_active) {
    bool effective_raw = raw_ring_active;
    if (simulated_ring_until_ms_ != 0) {
        if (!elapsed_reached(now_ms, simulated_ring_until_ms_)) {
            effective_raw = true;
        } else {
            simulated_ring_until_ms_ = 0;
        }
    }

    // 1. Update RTO window expiration
    if (state_.rto_enabled) {
        if (elapsed_reached(now_ms, rto_expires_ms_)) {
            disarm_rto();
        } else {
            uint32_t rem_ms = rto_expires_ms_ - now_ms;
            state_.rto_remaining_s = (rem_ms + 999U) / 1000U;
        }
    }

    // 2. Update active door-release pulse
    if (state_.door_opening && elapsed_reached(now_ms, open_end_ms_)) {
        state_.door_opening = false;
        outputs_.open_drv = false;
    }

    // 3. Envelope-based ring detection (handles 50 Hz AC zero-crossings & pulsed calls)
    bool new_ring_event = false;
    if (effective_raw) {
        if (!envelope_active_) {
            envelope_active_ = true;
            envelope_start_ms_ = now_ms;
            ring_confirmed_in_burst_ = false;
        }
        last_raw_active_ms_ = now_ms;
    } else if (envelope_active_) {
        if (static_cast<uint32_t>(now_ms - last_raw_active_ms_) >= profile_->ring_hold_ms) {
            envelope_active_ = false;
            ring_confirmed_in_burst_ = false;
            state_.ringing = false;
        }
    }

    if (envelope_active_ && !ring_confirmed_in_burst_) {
        if (static_cast<uint32_t>(now_ms - envelope_start_ms_) >= profile_->ring_confirm_ms) {
            bool cooldown_ok =
                (state_.ring_count == 0) ||
                (static_cast<uint32_t>(now_ms - state_.last_ring_ms) >= profile_->ring_cooldown_ms);
            ring_confirmed_in_burst_ = true;
            state_.ringing = true;
            if (cooldown_ok) {
                on_ring_confirmed(now_ms);
                new_ring_event = true;
            }
        }
    }

    // 4. Execute pending Ring-to-Open action once delay elapses
    if (rto_pending_open_ && elapsed_reached(now_ms, rto_trigger_at_ms_)) {
        if (trigger_open(now_ms)) {
            rto_pending_open_ = false;
            if (state_.rto_single_use) {
                state_.rto_enabled = false;
                state_.rto_remaining_s = 0;
            }
        }
    }

    outputs_.mute_drv = state_.mute_ringer;
    return new_ring_event;
}

}  // namespace vocat
