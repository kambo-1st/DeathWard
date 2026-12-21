#pragma once
#include "core/Types.hpp"

namespace dw {
// A sample before camera projection, HUD filtering, ray picking and game rules.
struct PlayerControls {
    bool w=false,a=false,s=false,d=false;
    Vector2 cursor{};
    bool rightMouse=false,space=false,e=false,place=false,active=false;
    Vector3 movement(const Camera3D &camera) const {
        const auto forward=unit(horizontal(sub(camera.target,camera.position)));
        const Vector3 right{-forward.z,0,forward.x};
        return add(mul(forward,float(w)-float(s)),mul(right,float(d)-float(a)));
    }
    static PlayerControls read(bool exhibition,bool debug,int activeBinding) {
        return {IsKeyDown(KEY_W),IsKeyDown(KEY_A),IsKeyDown(KEY_S),IsKeyDown(KEY_D),
                GetMousePosition(),IsMouseButtonDown(MOUSE_BUTTON_RIGHT),IsKeyPressed(KEY_SPACE),IsKeyPressed(KEY_E),
                IsKeyPressed(exhibition?KEY_Q:KEY_B) && !(debug && (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT))),
                IsKeyPressed(activeBinding==1?KEY_X:activeBinding==2?KEY_Z:KEY_C)};
    }
};
struct RecordedControls {
    PlayerControls keys;
    int reward=0; // 0 none, 1 or 2 is the numbered shortcut.
};
} // namespace dw
