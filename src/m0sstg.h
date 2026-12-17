#ifndef M0SS_TG_H
#define M0SS_TG_H

namespace M0SSTG {
constexpr unsigned MaxParts = 6;
constexpr unsigned HoldUs = 450000;
constexpr unsigned DisplayUs = 1500000;
constexpr unsigned Bit(unsigned part) { return 1u << part; }
constexpr unsigned Next(unsigned part, unsigned parts)
{
    return part + 1 < parts ? part + 1 : 0;
}
constexpr bool IsHold(unsigned elapsedUs) { return elapsedUs >= HoldUs; }

// Core 0 handles MIDI, panel, storage and USB. Core 1 also mixes and runs reverb.
constexpr unsigned CoreFor(unsigned part, unsigned parts)
{
    if (part == 0) return 1;
    if (parts == 6 && part == 5) return 1;
    return 2 + (part - 1) % 2;
}

enum class Action { None, Next, Toggle };
class Gesture {
public:
    void Press(unsigned now) { started = now; pending = true; fired = false; }
    bool Pending() const { return pending; }
    Action Update(unsigned now) {
        if (!pending || fired || !IsHold(now - started)) return Action::None;
        fired = true;
        return Action::Toggle;
    }
    Action Release(unsigned now) {
        if (!pending) return Action::None;
        const Action result = fired ? Action::None
            : (IsHold(now - started) ? Action::Toggle : Action::Next);
        pending = false;
        return result;
    }
private:
    unsigned started = 0;
    bool pending = false;
    bool fired = false;
};

enum class Color { Dark, Enabled, Disabled, SelectedEnabled, SelectedDisabled };
constexpr Color Led(unsigned part, unsigned count, unsigned selected, unsigned mask)
{
    if (part >= count) return Color::Dark;
    const bool enabled = (mask & Bit(part)) != 0;
    if (part == selected) return enabled ? Color::SelectedEnabled : Color::SelectedDisabled;
    return enabled ? Color::Enabled : Color::Disabled;
}
}
#endif
