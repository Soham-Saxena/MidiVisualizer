#pragma once

#include "Rect.hpp"
#include "NoteHistory.hpp"
#include "Clock.hpp"

class Renderer;

struct WidgetContext{
    const NoteHistory& history;
    const Clock::time_point now;
    Renderer& renderer;
};

class Widget{
    public:
        void setLocalArea(const Rect& area){
            localArea_ = area;
        }
        const Rect& getLocalArea() const{
            return localArea_;
        }

        virtual void draw(const WidgetContext& context) = 0;

        virtual ~Widget() = default;
    private:
        Rect localArea_;
};