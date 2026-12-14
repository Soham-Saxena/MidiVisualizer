#pragma once

class Rect{
    public:
        Rect() = default;
        Rect(float top, float bottom, float left, float right):
            top(top), bottom(bottom), left(left), right(right)
        {}
        float top = 0.0f, bottom = 0.0f, left = 0.0f, right = 0.0f;

        float getHeight() const{
            return (bottom - top);
        }
        float getWidth() const{
            return (right - left);
        }
};