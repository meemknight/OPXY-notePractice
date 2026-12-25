// Simulator-only host. The machine's control and display implementations are
// included from the machine source, and the frame binding comes from the SDK.
#include "control.cpp"
#include "display_binding.hpp"

namespace {
notepractice::ControlState control_state;
opxy::control::Input control_input;
opxy::control::Overlay control_output;
opxy::binding::DisplayState display_state;
opxy::draw::Input display_input;
opxy::binding::Frame display_frame;
}
extern "C" {
opxy::u32 sdk_control_copies(opxy::u32) { return 1; }
opxy::i32 sdk_control_display(opxy::u32 n) {
    return n < opxy::control::display_words ? control_output.display[n] : 0;
}
opxy::u32 opxy_display_abi() { return 6; }
opxy::u32 opxy_display_state_bytes() { return sizeof(display_state); }
opxy::u32 opxy_display_input_bytes() { return sizeof(display_input); }
opxy::u32 opxy_display_frame_bytes() { return sizeof(display_frame); }
opxy::binding::DisplayState* opxy_display_state() { return &display_state; }
opxy::draw::Input* opxy_display_input() { return &display_input; }
opxy::binding::Frame* opxy_display_frame() { return &display_frame; }
void opxy_display_reset() { opxy::binding::display_reset(&display_state, &display_frame); }
void opxy_display_render() { opxy::binding::display_render(&display_state, &display_input, &display_frame); }
opxy::u32 opxy_display_valid() { return opxy::binding::display_valid(&display_frame); }

void sim_reset() {
    control_input = {};
    control_output = {};
    control_input.track = 11;
    control_input.values[11][3] = 32767 << 16;
    control_input.values[11][4] = 12743 << 16; // Centre of track 3's enum range.
    control_input.values[11][7] = 20479 << 16; // Octave 0.
    notepractice::control_reset(control_state);
}
void sim_parameter(opxy::u32 slot, opxy::u32 value) {
    if (slot < 8 && value <= 32767) control_input.values[11][slot] = static_cast<opxy::i32>(value << 16);
}
void sim_page(opxy::u32 page) { if (page >= 1 && page <= 4) control_input.page_key = page; }
void sim_note(opxy::u32 pitch, opxy::u32 velocity, opxy::u32 pressed) {
    if (pitch > 127 || velocity > 127 || pressed > 1) return;
    if (control_input.note_count == opxy::control::input_note_capacity) { control_input.note_overflow = 1; return; }
    control_input.notes[control_input.note_count++] = {static_cast<opxy::u8>(pitch),
        static_cast<opxy::u8>(velocity), pressed != 0, 0};
}
void sim_tick(opxy::u32 elapsed_us) {
    control_input.elapsed_us = elapsed_us > 1000000 ? 1000000 : elapsed_us;
    control_output = {};
    opxy::track_control::Overlay overlay{control_output, {false, true, false}};
    notepractice::control(control_state, opxy::track_control::Input{control_input}, overlay);
    control_input.page_key = control_input.note_count = control_input.note_overflow = 0;
}
opxy::u32 sim_score() { return control_state.game.score; }
opxy::u32 sim_attempts() { return control_state.game.attempts; }
opxy::u32 sim_playing() { return control_state.game.playing; }
opxy::u32 sim_destination() { return (static_cast<opxy::u32>(control_output.display[2]) >> 25) & 15u; }
opxy::u32 sim_difficulty() { return control_state.game.difficulty + 1; }
opxy::i32 sim_octave() { return static_cast<opxy::i32>((static_cast<opxy::u32>(control_input.values[11][7]) >> 16)*4u/32768u)-2; }
}
