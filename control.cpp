#include "game.hpp"
#include <opxy/track_control/TrackControl.hpp>
namespace notepractice {
struct ControlState { Game game; opxy::u32 tempo_active; };
inline unsigned destination(opxy::i32 word) { return word<0 ? 0u : (static_cast<unsigned>(word)>>16)*9u/32768u; }
inline void control_reset(ControlState& s) { reset(s.game); s.tempo_active=0; }
inline void control(ControlState& s, const opxy::track_control::Input& in, opxy::track_control::Overlay& out) {
    Game& g=s.game; const auto mine = in.track();
    using Parameter = opxy::hardware::TrackParameter;
    const opxy::i32 p[] = {
        in.value(mine, Parameter::EngineControl1), in.value(mine, Parameter::EngineControl2),
        in.value(mine, Parameter::EngineControl3), in.value(mine, Parameter::EngineControl4),
        in.value(mine, Parameter::EngineControl5), in.value(mine, Parameter::EngineControl6),
        in.value(mine, Parameter::EngineControl7)
    };
    const auto route = opxy::hardware::InstrumentTrack::fromNumber(destination(p[4]));
    if (route) out.route(route.value());
    else out.clearRoute();
    const unsigned tempo=(p[0] < 0 ? 0u : static_cast<unsigned>(p[0]) >> 16)*180u/32767u;
    const unsigned low=53u+(p[2] < 0 ? 0u : static_cast<unsigned>(p[2]) >> 16)*23u/32767u;
    const unsigned high=53u+(p[3] < 0 ? 0u : static_cast<unsigned>(p[3]) >> 16)*23u/32767u;
    const unsigned mode=(p[1] < 0 ? 0u : static_cast<unsigned>(p[1]) >> 16)*5u/32768u;
    const unsigned difficulty=(p[5] < 0 ? 0u : static_cast<unsigned>(p[5]) >> 16)*5u/32768u;
    const unsigned lengths=(p[6] < 0 ? 0u : static_cast<unsigned>(p[6]) >> 16)*4u/32768u;
    if(g.length_mode!=lengths) { g.length_mode=static_cast<opxy::u8>(lengths); new_bar(g); }
    configure(g,low,high,mode,difficulty);
    if(s.tempo_active!=(tempo!=0)) {
        s.tempo_active=tempo!=0;
        new_bar(g); g.playing=0;
    }
    if(!tempo) {
        g.playing=0; g.elapsed=0;
    }
    // The elapsed interval comes before the queued input events.
    tick(g,in.elapsedMicroseconds(),tempo);
    for(unsigned i=0;i<in.notes().size();++i) {
        if(!in.notes()[i].pressed) continue;
        if(tempo && !g.playing && g.valid && in.notes()[i].pitch>=53 && in.notes()[i].pitch<=76) {
            g.playing=1; g.elapsed=0;
        }
        note(g,in.notes()[i].pitch,tempo);
    }
    // Pack each played pitch into five bits: four in word 3 and its high bit
    // in the corresponding displayed note byte. 31 means unanswered.
    for(unsigned i=0;i<8;++i) {
        const unsigned played=g.played[i]>=53 && g.played[i]<=76 ? g.played[i]-53 : 31;
        const unsigned note_byte=(g.notes[i]>=53 && g.notes[i]<=76 ? g.notes[i]-53 : 31u)
                                 | (static_cast<unsigned>(g.lengths[i])<<5) | ((played&16u)<<3);
        out.display()[i/4] |= static_cast<opxy::i32>(static_cast<opxy::u32>(note_byte) << ((i%4)*8));
        out.display()[3] |= static_cast<opxy::i32>(static_cast<opxy::u32>(played&15u) << (i*4));
        out.display()[4] |= static_cast<opxy::i32>(static_cast<opxy::u32>(g.grades[i]&7u) << (i*3));
    }
    const unsigned phase=tempo && g.playing ? scroll_phase(g,tempo) : 0;
    out.display()[2]=static_cast<opxy::i32>(g.index | ((static_cast<unsigned>(g.flat_bits)&31u)<<3) | (g.playing<<8) | (static_cast<unsigned>(g.signature)<<9) | (static_cast<unsigned>(g.mode)<<13) | (phase<<16) | (static_cast<unsigned>(g.correct)<<24) | (destination(p[4])<<25) | ((static_cast<unsigned>(g.flat_bits)>>5)<<29));
}
}
