#pragma once
#include <array>
#include <cstdint>

namespace test {
enum class Drum : uint8_t { FM, Snare, HiHat };

// -------- HIER EINSTELLEN --------
constexpr Drum selected_drum = Drum::FM;
constexpr bool cycle_all_drums = false; // true: FM -> Snare -> HiHat -> ...
constexpr unsigned hits_per_drum = 4;    // nur fuer cycle_all_drums
constexpr unsigned interval_ms = 5000;  // Abstand zwischen Triggerflanken
constexpr unsigned trigger_ms = 5;      // HIGH-Impuls
constexpr unsigned settle_ms = 20;      // DAC/VCA vor Trigger einschwingen lassen

// true: J17 Pin 1 -> Pin 1 usw. (Controller(5) und Drums(1)).
// false: falls das Kabel die drei abweichenden Netznamen bereits korrigiert.
constexpr bool j17_pin_to_pin = true;

// Alle Spannungen in Volt; Netznamen beziehen sich auf die DRUM-Platine.
// Startwerte sind bewusst vorsichtige Versuchswerte, keine kalibrierten Presets.
// SSI2164: 0 V = 0 dB, 0.33 V ~ -10 dB, 3.3 V ~ -100 dB.
constexpr float fm_volume       = 0.33f; // dac8
constexpr float snare_volume    = 0.33f; // dac7
constexpr float hihat_volume    = 0.33f; // dac6
constexpr float mute_voltage    = 3.30f; // nicht gewaehlte Drums
constexpr float free_vca        = 3.30f; // dac24

// FM Drum
constexpr float fm_mod_pitch    = 1.00f; // dac18 / DAC_FM_pitch
constexpr float fm_pb_level     = 0.50f; // dac19 / DAC_PB_Level
constexpr float fm_pb_decay     = 0.50f; // dac20 / DAC_PB_Decay
constexpr float fm_pitch        = 1.00f; // dac21 / DAC_pitch
constexpr float fm_decay        = 0.50f; // dac22 / DAC_decay
constexpr float fm_shape        = 1.00f; // dac23 / DAC_shape
constexpr bool fm_switch        = true;  // GP2 HIGH: FM-Pfad auf GND (aus)
constexpr bool mode_switch      = false; // GP3 LOW: DG413 SW3 an, SW4 aus

// Snare
constexpr float snare_attack    = 0.50f; // dac13 / DAC_Attack
constexpr float snare_snappy    = 1.00f; // dac14 / DAC_Snappy
constexpr float snare_drum_vca  = 1.00f; // dac15 / DAC_Drum_VCA
constexpr float snare_decay     = 0.50f; // dac16 / DAC_Decay
constexpr float snare_pitch     = 1.00f; // dac17 / DAC_Pitch

// Hi-Hat
constexpr float hihat_tone      = 1.00f; // dac9  / DAC_Tone
constexpr float hihat_decay     = 0.50f; // dac10 / DAC_Decay
constexpr float hihat_open      = 1.00f; // dac11 / DAC_open
constexpr float hihat_pitch     = 2.50f; // dac12 / DAC_pitch

constexpr float unused_dac      = 0.50f; // Controller dac1..5, nicht auf Drum-Platine
// -------- ENDE EINSTELLUNGEN --------

constexpr unsigned gpio_fm = 9, gpio_snare = 15, gpio_hihat = 14;
constexpr unsigned gpio_fm_switch = 2, gpio_mode_switch = 3;
constexpr std::array<Drum, 3> sequence{Drum::FM, Drum::Snare, Drum::HiHat};
constexpr unsigned trigger_pin(Drum d) {
    return d == Drum::FM ? gpio_fm : d == Drum::Snare ? gpio_snare : gpio_hihat;
}
constexpr Drum drum_for_hit(unsigned hit) {
    return cycle_all_drums ? sequence[(hit / hits_per_drum) % sequence.size()] : selected_drum;
}
// Drum-Netznummer -> Controller-Netznummer bei 1:1 J17-Verbindung.
constexpr unsigned controller_dac(unsigned drum_dac) {
    if (!j17_pin_to_pin) return drum_dac;
    switch (drum_dac) {
        case 6: return 7;
        case 7: return 8;
        case 8: return 6;
        default: return drum_dac;
    }
}
constexpr std::array<float,24> initial_voltages{
    unused_dac, unused_dac, unused_dac, unused_dac, unused_dac,
    mute_voltage, mute_voltage, mute_voltage,
    hihat_tone, hihat_decay, hihat_open, hihat_pitch,
    snare_attack, snare_snappy, snare_drum_vca, snare_decay, snare_pitch,
    fm_mod_pitch, fm_pb_level, fm_pb_decay, fm_pitch, fm_decay, fm_shape, free_vca
};
constexpr unsigned volume_dac(Drum d) {
    return d == Drum::FM ? 8 : d == Drum::Snare ? 7 : 6;
}
constexpr float volume(Drum d) {
    return d == Drum::FM ? fm_volume : d == Drum::Snare ? snare_volume : hihat_volume;
}
constexpr bool valid_config() {
    if (hits_per_drum == 0 || trigger_ms == 0 || settle_ms + trigger_ms + 100 >= interval_ms) return false;
    for (float v : initial_voltages) if (!(v >= 0.0f && v <= 5.0f)) return false;
    for (Drum d : sequence) if (!(volume(d) >= 0.0f && volume(d) <= 3.3f)) return false;
    return mute_voltage >= 0.0f && mute_voltage <= 3.3f && free_vca <= 3.3f;
}
static_assert(valid_config(), "Testwerte/Timing ausserhalb des vorgesehenen Bereichs");
}
