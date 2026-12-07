#include <iostream>
#include <queue>
#include <mutex>
#include <windows.h>
#include <atomic>
#include <mmsystem.h>

#pragma once

struct MidiMessage{
    unsigned status;
    unsigned note;
    unsigned velocity;

    bool isNoteOn() const;
    bool isNoteOff() const;
};

class MidiInput{
    public:
        MidiInput(UINT size = 1024) : count(midiInGetNumDevs()), queueLimit(size){}

        MidiInput(const MidiInput&) = delete;
        MidiInput& operator=(const MidiInput&) = delete;

        /**
         * Start reading from the Midi Input device and placing it in the queue.
         * Obtain message from `poll`.
         * @param deviceId The ID of the MIDI device to read from
         * @param logFail Boolean flag to determine whether failures are logged or not
         * @return Failure/success flag.
         */
        bool start(UINT deviceId, bool logFail = false);
        /**
         * Stops reading from the Midi Input device.
         * @param logFail Boolean flag to determine whether failures are logged or not.
         * @return Failure/succes flag.
         */
        bool stop(bool logFail = false);

        /**
         * Removes the top MidiMessage from the queue and places it into `message`.
         * @param message Reference to the MidiMessage to be filled.
         * @return Whether `message` has been updated or not.
         */
        bool poll(MidiMessage& message);
        /**
         * Returns whether process has encountered a callback error.
         */
        bool callbackError() const;

        /**
         * Prints device info.
         */
        void printInfo(UINT deviceId);

        ~MidiInput();
    private:
        static void CALLBACK onMidi(
            HMIDIIN, UINT message, DWORD_PTR instance, DWORD_PTR data, DWORD_PTR
        );
        void handleMessage(DWORD_PTR data);

        UINT count; //Device count.
        UINT queueLimit; //The maximum size of the queue.
        HMIDIIN handle_ = nullptr; //HDMI Input Handle.
        std::queue<MidiMessage> messages_; //Message Queue containing MidiMessages.
        std::mutex messageMutex_; //Message mutex for thread safe push/pop to queue.
        std::atomic<bool> callbackError_{false}; //for handling callback errors.
};