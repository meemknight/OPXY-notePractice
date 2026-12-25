#pragma once
#include "../control.cpp"

static void run_control(notepractice::ControlState& state, const opxy::control::Input& input,
                        opxy::control::Overlay& output) {
    opxy::track_control::Overlay overlay{output, {false, true, false}};
    notepractice::control(state, opxy::track_control::Input{input}, overlay);
}
