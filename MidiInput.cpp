#include "MidiInput.hpp"

MidiMessage decodeMidi(DWORD_PTR data){
    return {
        static_cast<unsigned>(data &         0xFF),
        static_cast<unsigned>((data >> 8) &  0xFF),
        static_cast<unsigned>((data >> 16) & 0xFF)
    };
} 

bool MidiMessage::isNoteOff() const{
    unsigned kind = status & 0xF0;
    return kind == 0x80 || (kind == 0x90 && velocity == 0);
}

bool MidiMessage::isNoteOn() const{
    unsigned kind = status & 0xF0;
    return (status & 0xF0) == 0x90 && velocity > 0;
}

bool MidiInput::start(UINT deviceId, bool logFail){
    if (deviceId >= this->count) {
        if (logFail) std::cerr << "deviceId is greater than number of available devices.\n";
        return false;
    }
    if (this->handle_ != nullptr){
        if (logFail) std::cerr << "Midi Device already created.";
        return false;
    }

    MMRESULT result = midiInOpen(
        &(this->handle_),
        deviceId,
        reinterpret_cast<DWORD_PTR>(&MidiInput::onMidi),
        reinterpret_cast<DWORD_PTR>(this),
        CALLBACK_FUNCTION
    );

    if (result != MMSYSERR_NOERROR){
        if (logFail) std::cerr << "Error in opening midi input.";
        return false;
    }
    result = midiInStart(handle_);
    if (result != MMSYSERR_NOERROR){
        midiInClose(handle_);
        this->handle_ = nullptr;
        if (logFail) std::cerr << "Error in starting midi input.";
        return false;
    }

    return true;
}

bool MidiInput::stop(bool logFail){
    if(this->handle_ == nullptr){
        if (logFail) std::cerr << "Input hasnt been started yet.";
        return false;
    }
    midiInStop(this->handle_);
    midiInClose(this->handle_);
    this->handle_ = nullptr;

    return true;
}

void MidiInput::printInfo(UINT deviceId){
    MIDIINCAPSA info{};
    MMRESULT result = midiInGetDevCapsA(deviceId, &info, sizeof(info));
    if (result == MMSYSERR_NOERROR)
        std::cout << "Device " << deviceId << " Name: " << info.szPname << '\n';
    else
        std::cout << "Error retrieving information for device ID " << deviceId <<"\n";
}

MidiInput::~MidiInput(){
    this->stop();
}
void CALLBACK MidiInput::onMidi(
    HMIDIIN, UINT message, DWORD_PTR instance, DWORD_PTR data, DWORD_PTR
){
    if (message != MIM_DATA) return;

    auto* input = reinterpret_cast<MidiInput*>(instance);
    try{
        input->handleMessage(data);
    }
    catch(...){
        input->callbackError_.store(true);
    }
}

void MidiInput::handleMessage(DWORD_PTR data){
    MidiMessage event = decodeMidi(data);

    std::lock_guard<std::mutex> lock(messageMutex_);
    if(messages_.size() >= this->queueLimit){
        callbackError_.store(true);
        return;
    }

    messages_.push(event);
}
bool MidiInput::poll(MidiMessage& message){
    std::lock_guard<std::mutex> lock(this->messageMutex_);
    if(this->messages_.empty())
        return false;

    message = this->messages_.front();
    this->messages_.pop();
    return true;
}
bool MidiInput::callbackError() const{
    return this->callbackError_.load();
}