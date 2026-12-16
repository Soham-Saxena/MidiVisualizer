#pragma once

#include <vector>

#include "Note.hpp"
#include "MidiMessage.hpp"

class NoteHistory{
    public:
        NoteHistory() = default;

        /**
         * @param noteLifetime How long finished notes are kept.
         */
        explicit NoteHistory(Clock::duration noteLifetime):
            noteLifetime_(noteLifetime)
        {}

        void update(const MidiMessage& msg);
        void prune(const Clock::time_point now);

        const std::vector<Note>& notes() const{
            return notes_;
        }
        bool isHeld(unsigned channel, unsigned key) const;
    private:
        std::vector<Note> notes_;
        Clock::duration noteLifetime_{std::chrono::milliseconds(5000)};
};