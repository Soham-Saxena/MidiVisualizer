#pragma once

#include <optional>

#include "Rect.hpp"
#include "NoteHistory.hpp"
#include "Clock.hpp"
#include "Renderer.hpp"

struct WidgetContext{
    const NoteHistory& history;
    const Clock::time_point now;
    Renderer& renderer;
};

struct Length{
    float fraction = 0.0f;
    float offset = 0.0f;

    float resolve(float start, float size) const{
        return start + fraction * size + offset;
    }
};

struct Placement{
    std::optional<Length> left{}, right{}, top{}, bottom{};
};

class Widget{
    public:
        const Rect& getLocalArea() const{
            return localArea_;
        }
        void setPlacement(Placement newP){
            p_.left = newP.left.value_or(p_.left);
            p_.right = newP.right.value_or(p_.right);
            p_.top = newP.top.value_or(p_.top);
            p_.bottom = newP.bottom.value_or(p_.bottom);
        }
        void updateArea(const Rect& area){
            localArea_.left = (p_.left).resolve(area.left, area.getWidth());
            localArea_.right = (p_.right).resolve(area.left, area.getWidth());
            localArea_.top = (p_.top).resolve(area.top, area.getHeight());
            localArea_.bottom = (p_.bottom).resolve(area.top, area.getHeight());
        }
        virtual void render(const WidgetContext& context){
            context.renderer.addClip(getLocalArea());
            draw(context);
            context.renderer.removeClip();
        }

        virtual ~Widget() = default;
    private:
        struct Placement_{
            Length left, right, top, bottom;
        };
        virtual void draw(const WidgetContext& context) = 0;
        Rect localArea_;
        Placement_ p_{
            .left = Length{.fraction = 0},
            .right = Length{.fraction = 1},
            .top = Length{.fraction = 0},
            .bottom = Length{.fraction = 1}
        };
};