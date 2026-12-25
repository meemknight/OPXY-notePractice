#include "../display.cpp"
#include "control_fixture.hpp"
#include <cstring>
#include <cstdio>
static opxy::i32 words[5];
extern "C" opxy::i32 sdk_control_display(opxy::u32 i) { return i<5 ? words[i] : 0; }
int main() {
    // D-flat sits on D; C-sharp sits on C.
    if(notepractice::staff_y(61,4,11)!=notepractice::pitch_y(62)) return 1;
    if(notepractice::staff_y(61,3,0)!=notepractice::pitch_y(60)) return 2;
    // F-sharp major spells the pitch F as E-sharp.
    if(notepractice::staff_y(65,4,6)!=notepractice::pitch_y(64)) return 3;
    if(notepractice::staff_y(65,4,0)!=notepractice::pitch_y(65)) return 4;
    notepractice::ControlState state; notepractice::control_reset(state);
    opxy::control::Input input={}; opxy::control::Overlay output={};
    input.track=11; input.page_key=1; // Default range is just F3 in this input.
    input.note_count=3;
    input.notes[0]={54,90,true,0}; input.notes[1]={53,90,true,0}; input.notes[2]={76,90,true,0};
    run_control(state,input,output);
    for(unsigned i=0;i<5;++i) words[i]=output.display[i];
    notepractice::DisplayState display_state; notepractice::display_reset(display_state);
    opxy::draw::Input draw_input={}; notepractice::Frame frame={};
    draw_input.slots[7]=20479 << 16; // Default octave 0.
    notepractice::display(display_state,opxy::SynthScreenInput{draw_input, false, {}, {}, {}},frame);
    if(frame.texts[23].chars[0] || frame.texts[24].chars[0]) return 14;
    // A wrong note replaces the target, even at the same staff position.
    if(frame.nodes[8].shade!=2 || frame.nodes[8].x!=70*opxy::draw::unit ||
       frame.nodes[38].shade!=2 || frame.nodes[0].x!=opxy::draw::hidden_x*opxy::draw::unit) return 5;
    // Correct is white; the current unanswered note is neutral; the other
    // mistake replaces its target and keeps its own position.
    if(frame.nodes[1].shade!=0 || frame.nodes[2].x!=opxy::draw::hidden_x*opxy::draw::unit ||
       frame.nodes[32].shade!=2 || frame.nodes[3].shade!=3 || frame.nodes[4].shade!=3) return 6;
    // Feedback at both ends of the packed 5-bit range remains independent.
    if(state.game.played[0]!=54 || state.game.played[1]!=53 || state.game.played[2]!=76) return 7;
    if(notepractice::transposed(53,-2)!=29 || notepractice::transposed(76,1)!=88) return 8;
    if(notepractice::pitch_y(43,false,true)!=165 || notepractice::pitch_y(53,false,true)!=129) return 9;
    // The same key is drawn one octave higher in treble, then two lower in bass.
    draw_input.slots[7]=28672 << 16;
    notepractice::display(display_state,opxy::SynthScreenInput{draw_input, false, {}, {}, {}},frame);
    if(frame.nodes[8].y!=notepractice::pitch_y(66)*opxy::draw::unit ||
       frame.nodes[94].x!=0 || frame.nodes[97].x!=opxy::draw::hidden_x*opxy::draw::unit) return 10;
    draw_input.slots[7]=0;
    notepractice::display(display_state,opxy::SynthScreenInput{draw_input, false, {}, {}, {}},frame);
    if(frame.nodes[8].y!=213*opxy::draw::unit || frame.nodes[97].x!=0 ||
       frame.nodes[94].x!=opxy::draw::hidden_x*opxy::draw::unit) return 11;
    for(unsigned i=132;i<136;++i) if(frame.nodes[i].x!=70*opxy::draw::unit) return 12;
    // G major's F-sharp belongs on the F3 line in bass clef.
    words[2]=(4u<<13) | (1u<<9);
    notepractice::display(display_state,opxy::SynthScreenInput{draw_input, false, {}, {}, {}},frame);
    if(frame.texts[25].y!=133*opxy::draw::unit || frame.texts[25].chars[0]!='#') return 13;
    const char* const key_names[12]={"C maj / A min","G maj / E min","D maj / B min","A maj / F# min",
      "E maj / C# min","B maj / G# min","F# maj / D# min","F maj / D min","Bb maj / G min",
      "Eb maj / C min","Ab maj / F min","Db maj / Bb min"};
    for(unsigned key=0;key<12;++key) {
        words[2]=static_cast<opxy::i32>((4u<<13)|(key<<9));
        notepractice::display(display_state,opxy::SynthScreenInput{draw_input, false, {}, {}, {}},frame);
        if(std::strcmp(frame.texts[23].chars,key_names[key])) return 15;
    }
    // The last note still displays its accidental while the name is hidden.
    words[2]=(2u<<13);
    words[1]=static_cast<opxy::i32>((static_cast<opxy::u32>(words[1])&0x00ffffffu)|(182u<<24));
    notepractice::display(display_state,opxy::SynthScreenInput{draw_input, false, {}, {}, {}},frame);
    if(frame.texts[23].chars[0] || frame.nodes[45].x!=393*opxy::draw::unit ||
       frame.nodes[85].x!=393*opxy::draw::unit) return 16;
    draw_input.slots[0]=10923 << 16;
    words[2]=(1u<<8)|(128u<<16);
    notepractice::display(display_state,opxy::SynthScreenInput{draw_input, false, {}, {}, {}},frame);
    if(frame.nodes[8].x!=opxy::draw::hidden_x*opxy::draw::unit || frame.texts[24].chars[0] ||
       frame.nodes[192].x!=70*opxy::draw::unit || frame.nodes[1].x!=94*opxy::draw::unit) return 17;
    words[2]=(1u<<8);
    notepractice::display(display_state,opxy::SynthScreenInput{draw_input, false, {}, {}, {}},frame);
    if(frame.nodes[8].x!=70*opxy::draw::unit) return 18;
    words[2]=(1u<<8)|3u;
    notepractice::display(display_state,opxy::SynthScreenInput{draw_input, false, {}, {}, {}},frame);
    if(frame.nodes[8].x!=opxy::draw::hidden_x*opxy::draw::unit) return 19;
    // Four consecutive values show a quarter, half, whole and eighth.
    input.note_count=0; input.values[11][6]=8192 << 16; output={};
    run_control(state,input,output);
    for(unsigned i=0;i<4;++i) state.game.lengths[i]=static_cast<opxy::u8>(i);
    output={}; run_control(state,input,output);
    for(unsigned i=0;i<5;++i) words[i]=output.display[i];
    draw_input.slots[0]=0; draw_input.slots[6]=8192 << 16;
    notepractice::display(display_state,opxy::SynthScreenInput{draw_input, false, {}, {}, {}},frame);
    if(frame.nodes[0].x==opxy::draw::hidden_x*opxy::draw::unit ||
       frame.nodes[169].x!=118*opxy::draw::unit || frame.nodes[177].x!=118*opxy::draw::unit ||
       frame.nodes[170].x!=166*opxy::draw::unit || frame.nodes[178].x!=opxy::draw::hidden_x*opxy::draw::unit ||
       frame.nodes[187].x!=214*opxy::draw::unit || frame.nodes[187].paint!=opxy::draw::Paint::fill_and_stroke ||
       frame.nodes[192].x!=opxy::draw::hidden_x*opxy::draw::unit) return 20;
    // Flats on the first and last note retain their spelling in packed status.
    input.values[11][1]=16384 << 16; input.values[11][6]=0; output={};
    run_control(state,input,output);
    for(unsigned i=0;i<8;++i) {state.game.notes[i]=54; state.game.played[i]=255;}
    state.game.notes[1]=55; state.game.flat_bits=0x81; state.game.index=0;
    output={}; run_control(state,input,output);
    for(unsigned i=0;i<5;++i) words[i]=output.display[i];
    draw_input.slots[7]=20479 << 16; notepractice::display(display_state,opxy::SynthScreenInput{draw_input, false, {}, {}, {}},frame);
    if(frame.nodes[46].x!=57*opxy::draw::unit ||
       frame.nodes[53].x!=393*opxy::draw::unit ||
       frame.nodes[0].y!=notepractice::pitch_y(54,true)*opxy::draw::unit ||
       frame.nodes[16].x!=opxy::draw::hidden_x*opxy::draw::unit ||
       frame.nodes[40].x!=153*opxy::draw::unit) return 21;
    input.values[11][0]=10923 << 16; input.values[11][1]=0; output={};
    run_control(state,input,output);
    for(unsigned i=0;i<8;++i) { state.game.notes[i]=53; state.game.played[i]=255; state.game.grades[i]=0; }
    state.game.playing=1;
    state.game.played[0]=53; state.game.grades[0]=1;
    state.game.played[1]=54; state.game.grades[1]=1;
    state.game.played[2]=53; state.game.grades[2]=4;
    output={}; run_control(state,input,output);
    for(unsigned i=0;i<5;++i) words[i]=output.display[i];
    draw_input.slots[0]=10923 << 16; notepractice::display(display_state,opxy::SynthScreenInput{draw_input, false, {}, {}, {}},frame);
    if(frame.nodes[0].shade!=1 || frame.nodes[31].shade!=2 || frame.nodes[2].shade!=0 ||
       std::strcmp(frame.texts[16].chars,"EARLY") || std::strcmp(frame.texts[17].chars,"EARLY") ||
       std::strcmp(frame.texts[18].chars,"PERFECT") ||
       frame.texts[16].y!=108*opxy::draw::unit ||
       frame.texts[17].y!=108*opxy::draw::unit ||
       frame.texts[18].y!=108*opxy::draw::unit) return 22;
    notepractice::length_glyph(frame,3,3,214,130,3,1);
    if(frame.nodes[187].shade!=1 || frame.nodes[187].paint!=opxy::draw::Paint::fill_and_stroke) return 23;
    notepractice::length_glyph(frame,3,3,214,130,3,2);
    if(frame.nodes[187].shade!=2 || frame.nodes[187].paint!=opxy::draw::Paint::fill_and_stroke) return 24;
    std::puts("PASS note spelling"); return 0;
}
