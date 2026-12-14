#pragma once

#include "MidiMessage.hpp"
#include <array>
#include <iostream>

struct KeyboardState{
    //Array of format `[channel][key]` that holds whether a specified key is current pressed or not.
    std::array<std::array<bool, 128>, 16> pressed{};
    
    /**
     * Updates the state of the keyboard given a @ref MidiMessage.
     * 
     * @param message The `MidiMessage` reference for updating state.
     * @param logFail Boolean flag to determine whether failures are logged or not.
     */
    void update(const MidiMessage& message, bool logFail = false){
        if (message.note >= 128) {
            if (logFail) std::cerr << "Message note is out of range.\n";
            return;
        }

        unsigned channel = message.status & 0x0F;
        if (message.isNoteOff())
            pressed[channel][message.note] = false;
        else if (message.isNoteOn()){
            pressed[channel][message.note] = true;
        }
    }
};