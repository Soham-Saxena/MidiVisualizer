#include "TypingInput.hpp"

#include <ranges>

void TypingInput::keyDown(char chr, Clock::time_point now){
    if (keyMap_.contains(chr)){
        int note = static_cast<int>(keyMap_.at(chr)) + (currOctave_ + 1) * 12 + currOffset_;
        if (note < 0 || note > 127) return;
        auto [it, inserted] = heldMap_.try_emplace(chr, note);
        if (inserted){
            MidiMessage msg;
            msg.note = it->second;
            msg.status = defaultStatus_;
            msg.velocity = velocity_;
            msg.timestamp = now;

            messageQueue_.push(msg);
        }
    }
}

void TypingInput::keyUp(char chr, Clock::time_point now){
    auto it = heldMap_.find(chr);
    if (it == heldMap_.end()) return;

    MidiMessage msg;
    msg.note = it->second;
    msg.status = defaultStatus_;
    msg.velocity = 0;
    msg.timestamp = now;

    messageQueue_.push(msg);
    heldMap_.erase(it);
}

void TypingInput::releaseAll(Clock::time_point now){
    for (unsigned note : std::views::values(heldMap_)){
        MidiMessage msg;
        msg.note = note;
        msg.status = defaultStatus_;
        msg.velocity = 0;
        msg.timestamp = now;

        messageQueue_.push(msg);
    }
    heldMap_.clear();
}

bool TypingInput::poll(MidiMessage& msg){
    if (!messageQueue_.empty()){
        msg = messageQueue_.front();
        messageQueue_.pop();

        return true;
    }
    return false;
}

