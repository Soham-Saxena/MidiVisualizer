#pragma once
#include "Clock.hpp"


struct MidiMessage{
    unsigned status;
    unsigned note;
    unsigned velocity;

    bool isNoteOn() const{
        return (status & 0xF0) == 0x90 && velocity > 0;
    }
    bool isNoteOff() const{
        unsigned kind = status & 0xF0;
        return kind == 0x80 || (kind == 0x90 && velocity == 0);
    }
    unsigned channel() const{
        return status & 0x0F;
    }
    Clock::time_point msgTimestamp{};
};