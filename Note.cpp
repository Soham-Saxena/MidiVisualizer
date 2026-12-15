#include "Note.hpp"
#include <array>
#include <stdexcept>

namespace{
    const std::array<std::string, 12> notes = 
        {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
}


std::string noteName(unsigned midiKey){
    if (midiKey >= 128)
        throw std::out_of_range{"Provided midi key is out of range."};

    int octave = static_cast<int>(midiKey / 12) - 1;
    unsigned note = midiKey % 12;

    return notes.at(note) + std::to_string(octave);
}

