// =============================================================================
// Camera.h - Part B camera system.
//
// Navigation modes (the "normal" ways to play):
//   FirstPerson - the camera IS the nurse's eyes (body hidden).
//   ThirdPerson - the camera floats behind and over the nurse's right shoulder,
//                 so her upper body is visible. It never leaves the room: if a
//                 wall is in the way, the camera slides closer to the nurse
//                 (and hides her if it ends up right behind her head).
//
// Overview modes (fixed cameras that frame the WHOLE room, the player can
// still walk around and is drawn so you can follow her):
//   Top   - straight down from above.
//   Front - from the front (south) side, slightly above.
//   Side  - from the right (east) side, slightly above.
// The distance is computed from the room size, the field of view and the
// window aspect ratio, so the room always fits, even after a resize.
// Any wall or ceiling the camera is OUTSIDE of is hidden so it never blocks
// the view (this also works during focus transitions).
//
// Focus (for the Interaction member) - works from every mode:
//     camera.startFocus(obj.focusCamPos, obj.focusCamTarget);   // glide to the object
//     if (camera.hasArrived()) { ...start / run the object's animation... }
//     camera.endFocus();                                         // glide back
//     if (!camera.isFocusing()) { ...camera is back: obj->resetToInitial()... }
// While focusing, Game ignores the movement keys (the player stands still).
// Camera::autoFocusPose() can suggest a focus position for any object.
//
// Shake (for the Lighting/Horror member) - works in every mode and during focus:
//   * Game passes the horror flag every frame (setHorrorMode). While horror is
//     on, the camera slowly sways and trembles; turning it on gives a jolt.
//     So the horror member only needs: game.setHorrorActive(true / false).
//   * Extra one-off shake (jump scare, door slam...):
//         camera.shake(1.5f, 0.6f);   // strength (1 = strong), seconds
//
// Game calls, once per frame (Camera member hook in Game::update):
//     m_camera.update(m_player, scene, dt);
// Keys (Game::processInput): V = perspectiveButton(), T/F/G = setMode(Top/Front/Side).
//
// Game also relies on: setViewportSize(), getView(), getProjection(),
// getPosition() - keep those working.
// =============================================================================
#pragma once

#include <glm/glm.hpp>

class GameObject;
class Player;
class Scene;
struct SceneBounds;

enum class CameraMode {
    FirstPerson,
    ThirdPerson,
    Top,
    Front,
    Side
};

class Camera {
public:
    // ---- Third-person tuning (meters, seconds) -----------------------------
    static constexpr float TP_PIVOT_HEIGHT = 1.55f;     // point we orbit around (nurse's neck/head)
    static constexpr float TP_DISTANCE = 2.2f;          // how far behind the pivot
    static constexpr float TP_SHOULDER = 0.45f;         // shift to the right (over the shoulder)
    static constexpr float TP_HEIGHT = 0.25f;           // a bit above the pivot
    static constexpr float TP_WALL_MARGIN = 0.15f;      // keep the lens this far from walls
    static constexpr float TP_MIN_HEIGHT = 0.3f;        // never below the floor
    static constexpr float TP_MAX_HEIGHT = 2.9f;        // never above the ceiling (walls are 3.2 m)
    static constexpr float TP_FOLLOW_SHARPNESS = 12.0f; // higher = follows the nurse faster
    static constexpr float TP_HIDE_BODY_DISTANCE = 0.6f; // closer than this (backed into a
                                                         // wall) -> hide the nurse so we never
                                                         // see the inside of her head

    // ---- Overview (Top / Front / Side) tuning -------------------------------
    static constexpr float OV_ELEVATION_DEG = 25.0f;    // Front/Side look down by this angle
    static constexpr float OV_PADDING = 0.5f;           // extra room around the walls (m)
    static constexpr float OV_DEFAULT_ROOM_HEIGHT = 3.2f; // used if the scene has no ceiling

    // ---- Focus tuning -----------------------------------------------------------
    static constexpr float FOCUS_TRANSITION_TIME = 0.8f; // seconds to glide in (and out)
    static constexpr float FOCUS_FILL = 0.9f;            // autoFocusPose: <1 = object fills more
    static constexpr float FOCUS_HIDE_BODY_BLEND = 0.3f; // hide the nurse once the glide is past
                                                         // this point (the straight path to the
                                                         // object can pass through her)

    // ---- Shake tuning -------------------------------------------------------
    static constexpr float SHAKE_MAX_ANGLE_DEG = 2.0f;  // camera rotation at strength 1
    static constexpr float SHAKE_MAX_OFFSET = 0.03f;    // camera movement (m) at strength 1
    static constexpr float HORROR_SHAKE_LEVEL = 0.6f;   // continuous shake while horror is on
    static constexpr float SHAKE_FADE_SPEED = 1.5f;     // how fast that level fades in/out (per s)
    static constexpr float HORROR_JOLT_STRENGTH = 1.5f; // one-off jolt when horror turns on
    static constexpr float HORROR_JOLT_TIME = 0.6f;     // seconds

    Camera(float fovDeg = 45.0f, float nearPlane = 0.05f, float farPlane = 200.0f);

    // Call when the window (framebuffer) size changes. Ignores 0 sizes
    // (minimized window) so the aspect ratio never becomes NaN/inf.
    void setViewportSize(int width, int height);

    // Main per-frame update: places the camera for the current mode, applies
    // the focus glide, shows or hides the nurse body, and hides the walls that
    // would block the view.
    void update(Player& player, Scene& scene, float dt);

    // ---- Modes ---------------------------------------------------------------
    void setMode(CameraMode mode);
    CameraMode getMode() const { return m_mode; }
    const char* getModeName() const;

    // True for Top / Front / Side.
    bool isOverview() const { return isOverviewMode(m_mode); }
    static bool isOverviewMode(CameraMode mode);

    // First person <-> third person (from an overview: switches the mode V returns to).
    void toggleFirstThirdPerson();

    // The "Perspective" button/key: from an overview it goes back to normal
    // navigation (the first/third person mode you had before); otherwise it
    // toggles first <-> third person.
    void perspectiveButton();

    // Skip the third-person smoothing on the next update (use after a
    // teleport, e.g. a scene switch, so the camera does not fly across the room).
    void snapNextFrame() { m_snap = true; }

    // ---- Focus (Interaction member) -----------------------------------------
    // Glide (FOCUS_TRANSITION_TIME seconds) to look from `eye` at `target`,
    // then stay there until endFocus(). Can be called from any mode, and again
    // while returning (it turns around smoothly).
    void startFocus(const glm::vec3& eye, const glm::vec3& target);
    // Same, using obj.focusCamPos / obj.focusCamTarget.
    void startFocus(const GameObject& obj);
    // Glide back to the normal camera of the current mode.
    void endFocus();
    // Stop focusing immediately, no glide (used on scene switch).
    void cancelFocus();

    bool isFocusing() const { return m_focusActive; }                  // from start until fully back
    bool hasArrived() const { return m_focusActive && !m_focusLeaving && m_focusWeight >= 1.0f; }
    bool isReturning() const { return m_focusActive && m_focusLeaving; }

    // Suggests a focus camera for `obj`: in front of it on the side facing
    // `viewerPos` (usually the player), slightly above, close enough that the
    // object fills most of the view, and kept inside the room.
    void autoFocusPose(const GameObject& obj, const glm::vec3& viewerPos,
                       const SceneBounds& bounds, glm::vec3& outEye, glm::vec3& outTarget) const;

    // ---- Shake (Lighting/Horror member) ---------------------------------------
    // Game calls this every frame with game.isHorrorActive(). Turning horror on
    // starts a slow creepy sway + tremble (fading in) with a short jolt;
    // turning it off fades the shake out.
    void setHorrorMode(bool on);
    bool isHorrorMode() const { return m_horror; }

    // One-off shake that dies out over `seconds` (strength 1 = strong, 2 = violent).
    // Adds on top of the horror shake. A stronger call replaces a weaker one.
    void shake(float strength, float seconds);

    // Current total shake strength (0 = still). Handy for HUD / sounds.
    float getShakeStrength() const { return m_shakeStrength; }

    // ---- Building blocks (also usable by teammates) -----------------------
    // First-person: eye = player feet + eye height, looking along player front.
    void followFirstPerson(const Player& player);

    // Third-person: behind + over the right shoulder, kept inside `bounds`.
    // Smoothly follows the player (time-based, same feel at any frame rate).
    void followThirdPerson(const Player& player, const SceneBounds& bounds, float dt);

    // Fixed camera that frames the whole room for Top / Front / Side.
    void followOverview(const Scene& scene);

    // Generic: look from `eye` toward `target` (up = world +Y).
    void lookAt(const glm::vec3& eye, const glm::vec3& target);
    // Same, with a custom up vector (needed when looking straight down).
    void lookAt(const glm::vec3& eye, const glm::vec3& target, const glm::vec3& up);

    const glm::mat4& getView() const { return m_view; }
    glm::mat4 getProjection() const;
    const glm::vec3& getPosition() const { return m_position; }
    glm::vec3 getFront() const { return m_front; }

    float getFov() const { return m_fovDeg; }
    void setFov(float fovDeg) { m_fovDeg = fovDeg; }
    float getAspect() const { return m_aspect; }

private:
    // Where the third-person camera WANTS to be this frame (inside the room).
    glm::vec3 thirdPersonEye(const Player& player, const SceneBounds& bounds) const;

    // Returns start + offset, cut short so it stops TP_WALL_MARGIN before any
    // wall and stays between the floor and ceiling limits. `start` must be inside.
    static glm::vec3 moveInsideRoom(const glm::vec3& start, const glm::vec3& offset,
                                    const SceneBounds& bounds);

    // Ceiling height of the scene (from its "ceiling" object).
    static float roomHeight(const Scene& scene);

    // Blends the normal camera (already placed this frame) toward the focus pose.
    void applyFocus(float dt);

    // Adds the shake (rotation + small movement) on top of the final camera.
    void applyShake(float dt);

    // Hide every wall / the ceiling that the camera is outside of.
    void updateWallVisibility(Scene& scene) const;

    float m_fovDeg;
    float m_near;
    float m_far;
    float m_aspect = 16.0f / 9.0f;

    CameraMode m_mode = CameraMode::FirstPerson;
    CameraMode m_lastNavMode = CameraMode::FirstPerson; // where V returns to from an overview
    bool m_modeChanged = true; // true so the first update() sets body visibility
    bool m_snap = true;        // third person: jump straight to the target position once
    glm::vec3 m_tpEye{ 0.0f }; // third person: smoothed eye position

    // Focus state: weight 0 = normal camera, 1 = fully at the focus pose.
    bool m_focusActive = false;
    bool m_focusLeaving = false;
    float m_focusWeight = 0.0f; // linear 0..1 (time-based)
    float m_focusBlend = 0.0f;  // eased 0..1 (smoothstep of the weight), used for the pose
    glm::vec3 m_focusEye{ 0.0f };
    glm::vec3 m_focusTarget{ 0.0f, 0.0f, -1.0f };

    // Shake state.
    bool m_horror = false;
    float m_shakeTime = 0.0f;      // runs forever; drives the wobble curves
    float m_horrorLevel = 0.0f;    // fades toward HORROR_SHAKE_LEVEL or 0
    float m_kickStrength = 0.0f;   // one-off shake
    float m_kickDuration = 0.0f;
    float m_kickTime = 0.0f;       // time since the one-off shake started
    float m_shakeStrength = 0.0f;  // total this frame

    // Final camera of this frame.
    glm::vec3 m_position{ 0.0f };
    glm::vec3 m_front{ 0.0f, 0.0f, -1.0f };
    glm::vec3 m_up{ 0.0f, 1.0f, 0.0f };
    glm::mat4 m_view{ 1.0f };
};
