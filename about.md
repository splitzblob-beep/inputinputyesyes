# Input Buffer

Ever tapped a hair too early and watched the cube land without jumping? **Input Buffer** remembers clicks you make slightly too early and uses them the moment the game can.

## How it works
- When you let go of the jump button, and your click hasn't done anything yet, the mod keeps it held for a short **buffer window** (counted from when you pressed).
- As soon as the click does something (a jump, an orb, a gravity flip, a dash), or the window runs out, it lets go.
- Clicks that already did something are released instantly, so normal gameplay feels exactly the same.

## Settings
- **Enable Input Buffer**: master switch
- **Buffer Window (ms)**: how forgiving it is (default 100 ms)
- **Buffer in Platformer Levels**
- **A toggle for every gamemode**: Cube, Ship, Ball, UFO, Wave, Robot, Spider and Swing. Ship and Wave start **off**, because a longer hold changes how they fly.

In dual mode, a click is only buffered if **every** player it controls is in an enabled gamemode.

> This mod changes your inputs. Don't use it for runs you submit to demon lists or other leaderboards that require unmodified gameplay.
