#pragma once

#include <vector>
#include <array>

#include "Note.hpp"
#include "MidiMessage.hpp"
#include "Clock.hpp"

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

        void setNoteLifetime(Clock::duration newTime){
            noteLifetime_ = newTime;
        }
    private:
        std::vector<Note> notes_;
        std::array<std::array<bool, 128>, 16> pressed_{};
        Clock::duration noteLifetime_{std::chrono::milliseconds(5000)};
};