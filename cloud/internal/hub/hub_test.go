package hub

import (
	"encoding/json"
	"errors"
	"testing"
)

func TestHubLifecycleAndCommand(t *testing.T) {
	h := New()

	var received []byte
	h.Register("vocat-1234", func(payload []byte) error {
		received = append([]byte(nil), payload...)
		return nil
	})

	h.UpdateState(DeviceState{
		DeviceID:   "vocat-1234",
		Driver:     "analog_4n",
		Ringing:    true,
		RingCount:  3,
		RtoEnabled: true,
	})

	list := h.List()
	if len(list) != 1 {
		t.Fatalf("expected 1 device, got %d", len(list))
	}
	if !list[0].Online || !list[0].Ringing || list[0].RingCount != 3 {
		t.Fatalf("unexpected device state: %+v", list[0])
	}

	if err := h.SendCommand("vocat-1234", map[string]any{"open": true, "pulse_ms": 800}); err != nil {
		t.Fatalf("SendCommand failed: %v", err)
	}

	var decoded map[string]any
	if err := json.Unmarshal(received, &decoded); err != nil {
		t.Fatalf("invalid json sent to device: %v", err)
	}
	if decoded["open"] != true {
		t.Fatalf("expected open=true, got %v", decoded["open"])
	}

	h.Unregister("vocat-1234")
	err := h.SendCommand("vocat-1234", map[string]any{"open": true})
	if !errors.Is(err, ErrDeviceOffline) {
		t.Fatalf("expected ErrDeviceOffline, got %v", err)
	}
}
