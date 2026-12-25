#include "control_fixture.hpp"

int main() {
    for (unsigned target=0; target<=8; ++target) {
        const unsigned word=((2*target+1)*32768u/18u)<<16;
        if(notepractice::destination(static_cast<opxy::i32>(word))!=target) return 4;
    }
    notepractice::ControlState state;
    notepractice::control_reset(state);
    opxy::control::Input in = {};
    opxy::control::Overlay out = {};
    in.track = 11;
    in.values[11][3] = 32767 << 16;
    in.values[11][4] = 12743 << 16;
    run_control(state, in, out);
    if (state.game.playing || state.game.low != 53 || state.game.high != 76) return 1;
    if ((static_cast<opxy::u32>(out.display[2])>>25 & 15u)!=3) return 5;
    if(state.game.difficulty!=0) return 6;
    in.page_key=0;
    in.values[11][5]=static_cast<opxy::i32>(29491u<<16);
    out={}; run_control(state,in,out);
    if(state.game.difficulty!=4) return 7;
    in.page_key = 0;
    const unsigned expected = state.game.notes[0];
    in.note_count = 2;
    in.notes[0] = {static_cast<opxy::u8>(expected == 53 ? 54 : 53), 90, true, 0};
    in.notes[1] = {state.game.notes[1], 90, true, 0};
    out = {};
    run_control(state, in, out);
    if (state.game.score != 1 || state.game.attempts != 2 || state.game.index != 2 ||
        state.game.played[0]!=in.notes[0].pitch || state.game.played[1]!=in.notes[1].pitch) return 2;
    in.note_count = 0;
    in.values[11][2] = 32767 << 16;
    out = {};
    run_control(state, in, out);
    if (state.game.low != 76 || state.game.high != 76) return 3;
    notepractice::ControlState timed; notepractice::control_reset(timed);
    opxy::control::Input tick_input={}; opxy::control::Overlay tick_output={};
    tick_input.track=11; tick_input.values[11][0]=10923 << 16; // 60 bpm
    run_control(timed,tick_input,tick_output);
    if(timed.game.playing) return 9;
    tick_input.note_count=1; tick_input.notes[0]={53,90,true,0}; tick_output={};
    run_control(timed,tick_input,tick_output);
    if(!timed.game.playing || timed.game.score!=1 || timed.game.elapsed) return 10;
    tick_input.note_count=0; tick_input.elapsed_us=1000000; tick_output={};
    run_control(timed,tick_input,tick_output);
    timed.game.elapsed=900000;
    tick_input.elapsed_us=500000; tick_input.note_count=1;
    tick_input.notes[0]={54,90,true,0}; tick_output={};
    run_control(timed,tick_input,tick_output);
    if(timed.game.index!=0 || timed.game.stream_count!=2 || timed.game.attempts!=4 || timed.game.elapsed!=400000 ||
       timed.game.played[0]!=255 || timed.game.played[1]!=54) return 8;
    tick_input.values[11][0]=0; tick_input.note_count=0; tick_input.elapsed_us=1000000; tick_output={};
    run_control(timed,tick_input,tick_output);
    if(timed.game.playing || timed.game.elapsed || timed.game.index!=0 || timed.game.correct) return 11;
    tick_input.note_count=1; tick_input.notes[0]={53,90,true,0}; tick_output={};
    run_control(timed,tick_input,tick_output);
    if(timed.game.index!=1 || timed.game.attempts!=5) return 12;
    tick_input.values[11][0]=10923 << 16; tick_input.note_count=0; tick_output={};
    run_control(timed,tick_input,tick_output);
    if(timed.game.playing || timed.game.index!=0) return 13;
    tick_input.page_key=1; tick_output={}; run_control(timed,tick_input,tick_output);
    if(timed.game.playing) return 14;
    tick_input.page_key=0; tick_input.note_count=1; tick_input.notes[0]={53,90,false,0}; tick_output={};
    run_control(timed,tick_input,tick_output);
    if(timed.game.playing) return 15;
    tick_input.notes[0].pressed=true; tick_output={}; run_control(timed,tick_input,tick_output);
    if(!timed.game.playing || timed.game.elapsed) return 16;
    // A second press before the next onset records the upcoming note early.
    tick_input.elapsed_us=200000; tick_output={}; run_control(timed,tick_input,tick_output);
    if(timed.game.attempts!=7 || timed.game.index!=0 || timed.game.grades[1]!=1) return 17;
    // The already-played early note survives when it reaches the play line.
    tick_input.note_count=0; tick_input.elapsed_us=800000; tick_output={};
    run_control(timed,tick_input,tick_output);
    if(timed.game.index!=0 || timed.game.stream_count!=1 || timed.game.attempts!=7 || timed.game.grades[0]!=1) return 18;
    // A fresh note played late still scores and receives LATE.
    tick_input.elapsed_us=1000000; tick_input.note_count=0; tick_output={};
    run_control(timed,tick_input,tick_output);
    const unsigned score_before_late=timed.game.score;
    tick_input.elapsed_us=150001; tick_input.note_count=1; tick_output={};
    run_control(timed,tick_input,tick_output);
    if(timed.game.attempts!=8 || timed.game.score!=score_before_late+1 || timed.game.grades[0]!=2) return 19;
    return 0;
}
