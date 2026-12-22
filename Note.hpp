#pragma once

#include <string>
#include <optional>

#include "Clock.hpp"

std::string noteName(unsigned midiKey);

struct Note{
    unsigned key;
    unsigned channel;
    unsigned velocity;

    Clock::time_point startTime;
    std::optional<Clock::time_point> endTime;

    bool isHeld() const{
        return !endTime.has_value();
    }
    bool isFinished() const{
        return endTime.has_value();
    }
};
