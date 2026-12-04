// Input Buffer — a Geode mod for Geometry Dash
//
// The problem: if you tap slightly too early (e.g. just before the cube lands,
// or just before you reach an orb), the tap is already released by the time
// the game could use it, so nothing happens and you die.
//
// The fix: when you release the jump button, and your press has not done
// anything yet, the mod keeps the button "held" for a short window (measured
// from when you pressed). As soon as the press does something (a jump, an orb,
// a gravity flip, a dash...) or the window runs out, the held release is sent.
// Presses that already did something are released instantly, so normal play
// feels exactly the same.

#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

namespace {
    constexpr int kJumpButton = static_cast<int>(PlayerButton::Jump);

    template <class T>
    T setting(std::string_view key) {
        return Mod::get()->getSettingValue<T>(key);
    }

    double bufferWindowSeconds() {
        return static_cast<double>(setting<int64_t>("buffer-window")) / 1000.0;
    }

    bool gamemodeEnabled(PlayerObject* p) {
        if (!p) return false;
        if (p->m_isShip)   return setting<bool>("mode-ship");
        if (p->m_isBird)   return setting<bool>("mode-ufo");
        if (p->m_isBall)   return setting<bool>("mode-ball");
        if (p->m_isDart)   return setting<bool>("mode-wave");
        if (p->m_isRobot)  return setting<bool>("mode-robot");
        if (p->m_isSpider) return setting<bool>("mode-spider");
        if (p->m_isSwing)  return setting<bool>("mode-swing");
        return setting<bool>("mode-cube");
    }

    // What the player looked like before a frame, so we can tell whether the
    // press "did something" during that frame.
    struct Snapshot {
        bool onGround = false;
        bool upsideDown = false;
        bool dashing = false;
        bool ringJumped = false;
        double lastJumpTime = 0.0;
    };

    Snapshot snapshotOf(PlayerObject* p) {
        Snapshot s;
        if (!p) return s;
        s.onGround = p->m_isOnGround;
        s.upsideDown = p->m_isUpsideDown;
        s.dashing = p->m_isDashing;
        s.ringJumped = p->m_ringJumpedSincePress;
        s.lastJumpTime = p->m_lastJumpTime;
        return s;
    }

    // One tracked press per input side (player 1 / player 2 controls).
    struct PendingPress {
        bool active = false;      // a press is being tracked
        bool consumed = false;    // the press already did something
        bool releaseHeld = false; // the real release came in and is being held back
        double elapsed = 0.0;     // seconds since the press
    };
}

// Marks a player whenever the game registers a jump for it.
class $modify(BufferPlayer, PlayerObject) {
    struct Fields {
        bool jumpedThisFrame = false;
    };

    void incrementJumps() {
        PlayerObject::incrementJumps();
        m_fields->jumpedThisFrame = true;
    }
};

class $modify(BufferLayer, GJBaseGameLayer) {
    struct Fields {
        PendingPress side1;
        PendingPress side2;
        bool bypass = false;
    };

    PendingPress& slotFor(bool isPlayer1) {
        return isPlayer1 ? m_fields->side1 : m_fields->side2;
    }

    // Which players a press on this side actually controls.
    std::vector<PlayerObject*> affectedPlayers(bool isPlayer1) {
        bool dual = m_gameState.m_isDualMode && m_player2;
        bool twoPlayer = m_levelSettings && m_levelSettings->m_twoPlayerMode;
        if (!dual) return { m_player1 };
        if (twoPlayer) return { isPlayer1 ? m_player1 : m_player2 };
        return { m_player1, m_player2 };
    }

    bool shouldBuffer(bool isPlayer1) {
        if (!setting<bool>("enabled")) return false;
        if (m_isPlatformer && !setting<bool>("platformer")) return false;
        auto players = this->affectedPlayers(isPlayer1);
        if (players.empty()) return false;
        for (auto* p : players) {
            if (!p || p->m_isDead) return false;
            // In dual mode every controlled player must be in an enabled mode,
            // so e.g. a ship in dual never gets a longer hold than you gave it.
            if (!gamemodeEnabled(p)) return false;
        }
        return true;
    }

    void sendHeldRelease(bool isPlayer1) {
        auto& slot = this->slotFor(isPlayer1);
        slot = PendingPress{};
        m_fields->bypass = true;
        this->handleButton(false, kJumpButton, isPlayer1);
        m_fields->bypass = false;
    }

    void flushAll() {
        if (m_fields->side1.releaseHeld) this->sendHeldRelease(true);
        if (m_fields->side2.releaseHeld) this->sendHeldRelease(false);
        m_fields->side1 = PendingPress{};
        m_fields->side2 = PendingPress{};
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        if (m_fields->bypass || button != kJumpButton) {
            return GJBaseGameLayer::handleButton(down, button, isPlayer1);
        }

        auto& slot = this->slotFor(isPlayer1);

        if (down) {
            // A new click while an old release is still held: let go of the
            // old one first so the new click counts as a fresh press.
            if (slot.releaseHeld) this->sendHeldRelease(isPlayer1);
            slot = PendingPress{};
            slot.active = true;
            return GJBaseGameLayer::handleButton(down, button, isPlayer1);
        }

        // Release: hold it back only if the press hasn't done anything yet
        // and we're still inside the buffer window.
        if (slot.active && !slot.consumed && slot.elapsed < bufferWindowSeconds()
            && this->shouldBuffer(isPlayer1)) {
            slot.releaseHeld = true;
            return;
        }

        slot = PendingPress{};
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    bool playerActed(PlayerObject* p, Snapshot const& before) {
        if (!p) return false;
        auto* bp = static_cast<BufferPlayer*>(p);
        if (bp->m_fields->jumpedThisFrame) return true;
        if (p->m_ringJumpedSincePress && !before.ringJumped) return true;
        if (p->m_isDashing && !before.dashing) return true;
        if (p->m_isUpsideDown != before.upsideDown) return true;
        if (before.onGround && !p->m_isOnGround) return true;
        if (p->m_lastJumpTime != before.lastJumpTime) return true;
        return false;
    }

    void update(float dt) {
        Snapshot before1 = snapshotOf(m_player1);
        Snapshot before2 = snapshotOf(m_player2);
        if (m_player1) static_cast<BufferPlayer*>(m_player1)->m_fields->jumpedThisFrame = false;
        if (m_player2) static_cast<BufferPlayer*>(m_player2)->m_fields->jumpedThisFrame = false;

        GJBaseGameLayer::update(dt);

        double window = bufferWindowSeconds();

        for (bool isPlayer1 : { true, false }) {
            auto& slot = this->slotFor(isPlayer1);
            if (!slot.active) continue;

            slot.elapsed += dt;

            if (!slot.consumed) {
                for (auto* p : this->affectedPlayers(isPlayer1)) {
                    Snapshot const& before = (p == m_player1) ? before1 : before2;
                    if (this->playerActed(p, before)) {
                        slot.consumed = true;
                        break;
                    }
                }
            }

            if (slot.releaseHeld &&
                (slot.consumed || slot.elapsed >= window || !this->shouldBuffer(isPlayer1))) {
                this->sendHeldRelease(isPlayer1);
            }
        }
    }
};

// Never carry a held click across a respawn.
class $modify(BufferPlayLayer, PlayLayer) {
    void resetLevel() {
        static_cast<BufferLayer*>(static_cast<GJBaseGameLayer*>(this))->flushAll();
        PlayLayer::resetLevel();
    }
};
