#pragma once

#include <array>
#include <cstdint>
#include <utility>

#include "Rect.hpp"

class KeyboardLayout{
    public:
        /**
         * @param firstNote The `MIDI` value of the first note of the keyboard layout.
         * @param keyCount The total number of keys in the keyboard layout
         * @param whiteKeyRatio The ratio of the white key with respect to the render windows entire size.
         * @param blackKeyRatio The ratio of the black keys `height`, `width` with respect to white key dimensions
         * @note `Ratios` must be between `[0, 1]`.
         */
        KeyboardLayout(
            unsigned firstNote = 36, 
            unsigned keyCount = 61, 
            float whiteKeyRatio = 0.25,
            std::pair<float, float> blackKeyRatio = {0.65, 0.4}
        ) : 
            firstMidiNote_(firstNote), 
            keyCount_(keyCount),
            whiteKeyRatio_(whiteKeyRatio),
            blackKeyRatio_(blackKeyRatio)
        {} 

        //Returns the first note of the keyboard layout.
        unsigned getFirstNote() const{
            return firstMidiNote_;
        }
        //Returns the last note of the keyboard layout.
        unsigned lastMidiNote() const{
            return firstMidiNote_ + keyCount_ - 1;
        }
        //Returns whether provided midiKey is a white key or not.
        static bool isWhiteKey(unsigned midiKey){
            return (whiteKeys_.at((midiKey % 12) + 1) - whiteKeys_.at(midiKey % 12) != 0);
        }
        //Returns whether provided `midiKey` is a `C` or not.
        static bool isC(unsigned midiKey){
            return midiKey % 12 == 0;
        }
        //Returns whether provided midiKey is in range of the keyboard layout.
        bool contains(unsigned midiKey) const{
            return (firstMidiNote_ <= midiKey) && (midiKey <= lastMidiNote());
        }

        /**
         * Returns the rectangular dimensions of specified key based on renderer size.
         * 
         * @param midiKey The midiKey whos rectangle is to be calculated.
         * @param size The renderers size.
         */
        Rect keyRect(unsigned midiKey, const Rect& size) const;
        /**
         * Returns the area above the keyboard for renderer to draw on.
         * 
         * @param size The renderers size.
         */
        Rect areaAboveKeyboard(const Rect& size) const;
    private:
        unsigned firstMidiNote_;
        unsigned keyCount_;
        float whiteKeyRatio_;
        std::pair<float, float> blackKeyRatio_;

        int whiteKeyCount(unsigned key) const{
            return whiteKeyCount(key, this->firstMidiNote_);
        }
        int whiteKeyCount(unsigned key, unsigned startKey) const{
            int secondKey = (key / 12) * this->whiteKeys_.back() + this->whiteKeys_.at(key % 12);
            int firstKey = (startKey / 12) * this->whiteKeys_.back() + this->whiteKeys_.at(startKey % 12);

            return secondKey - firstKey;
        }
        unsigned whiteKeyCount() const {
            unsigned lastMidiNote = this->lastMidiNote();
            return whiteKeyCount(lastMidiNote) + (this->isWhiteKey(lastMidiNote) ? 1 : 0);
        }
        float keyboardTop(const Rect& area) const;
        static constexpr std::array<int8_t, 13> whiteKeys_ = {0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6, 7};
};