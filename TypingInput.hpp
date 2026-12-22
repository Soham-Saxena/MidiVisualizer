#pragma once

#include <unordered_map>
#include <queue>
#include <stdexcept>
#include <algorithm>

#include "MidiMessage.hpp"
#include "Clock.hpp"


class TypingInput{
    public:
        TypingInput() = default;

        void keyDown(char chr, Clock::time_point now);
        void keyUp(char chr, Clock::time_point now);
        void releaseAll(Clock::time_point now);
        void octaveUp(int octaves = 1){
            currOctave_ += octaves;
            clampOctave_();
        }
        void octaveDown(int octaves = 1){
            currOctave_ -= octaves;
            clampOctave_();  
        }
        void offsetUp(int offset = 1){
            currOffset_ += offset;
            clampOffset_();
        }
        void offsetDown(int offset = 1){
            currOffset_ -= offset;
            clampOffset_();
        }
        bool poll(MidiMessage& msg);
    private:
        int currOctave_ = 4;
        int currOffset_ = 0;
        unsigned velocity_ = 100;
        unsigned defaultStatus_ = 0x90;
        static inline const std::pair<int, int> octaveRange_{-1, 9};
        static inline const std::pair<int, int> offsetRange_{-12, 12};
        std::queue<MidiMessage> messageQueue_;

        void clampOffset_(){
            currOffset_ = std::clamp(currOffset_, offsetRange_.first, offsetRange_.second);
        }
        void clampOctave_(){
            currOctave_ = std::clamp(currOctave_, octaveRange_.first, octaveRange_.second);
        }

        std::unordered_map<char, unsigned> heldMap_;
        static inline const std::unordered_map<char, unsigned> keyMap_ = {
            {'Z', 0},  {'S', 1},  {'X', 2},  {'D', 3},  {'C', 4},  {'V', 5},
            {'G', 6},  {'B', 7},  {'H', 8},  {'N', 9},  {'J', 10}, {'M', 11},
        
            {'Q', 12}, {'2', 13}, {'W', 14}, {'3', 15}, {'E', 16}, {'R', 17},
            {'5', 18}, {'T', 19}, {'6', 20}, {'Y', 21}, {'7', 22}, {'U', 23},
        };
};