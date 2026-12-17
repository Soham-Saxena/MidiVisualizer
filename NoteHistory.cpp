#include "NoteHistory.hpp"

#include <algorithm>
#include <ranges>

namespace{
    auto isActiveNote(const unsigned channel, const unsigned key){
        return [channel, key](const Note& note) {
            return (
                note.channel == (channel) && 
                note.key == (key) &&
                note.isHeld() 
            );
        };
    }
}

void NoteHistory::update(const MidiMessage& msg){
    if (msg.note >= 128) return;

    Note newNote{};
    newNote.key = msg.note;
    newNote.channel = msg.channel();
    newNote.velocity = msg.velocity;
    auto it = std::ranges::find_if(
        notes_ | std::views::reverse, 
        isActiveNote(
            msg.channel(),
            msg.note
        )
    );
    if (msg.isNoteOn()){
        if (it != notes_.rend())
            it->endTime = msg.msgTimestamp;
        newNote.startTime = msg.msgTimestamp;
        notes_.push_back(newNote);

        pressed_.at(msg.channel()).at(msg.note) = true;
    }
    else if (msg.isNoteOff()){
        if (it != notes_.rend()){
            it->endTime = msg.msgTimestamp;
        }

        pressed_.at(msg.channel()).at(msg.note) = false;
    }  
}
void NoteHistory::prune(const Clock::time_point now){
    Clock::time_point expired = now - noteLifetime_;

    std::erase_if(notes_, [&expired](const Note& n) {return n.isFinished() && n.endTime <= expired;});
}

bool NoteHistory::isHeld(unsigned channel, unsigned key) const{
    return pressed_.at(channel).at(key);
}



