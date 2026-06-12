# Vortex Revival - Circular Breakout for Rockbox Y1

A circular Breakout-style game designed specifically for the Y1's scroll wheel.

## Game Concept

Instead of a traditional paddle at the bottom of the screen, the paddle rotates
around a central circle of bricks. The scroll wheel maps directly to paddle
position, creating an intuitive one-handed gaming experience.

## Controls

| Input | Action |
|-------|--------|
| Scroll Wheel | Rotate paddle around the circle |
| Center Button | Launch ball / activate power-up |
| Menu Button | Pause game |

## Features (Planned)

- [ ] 8 wheel sectors mapped to paddle positions
- [ ] Haptic feedback on sector boundaries
- [ ] Progressive levels with increasing difficulty
- [ ] Power-ups (multi-ball, wide paddle, slow ball)
- [ ] High score persistence
- [ ] Multiple brick rings per level

## Building

```bash
cd plugins/vortex-revival
make
```

## TODO

- Implement proper arc-based collision detection
- Add power-up system
- Add sound effects via Rockbox PCM
- Optimize rendering for 30 FPS on Y1 hardware
- Add save/resume support

## Estimated Completion

2-3 weeks (see masterplan section 4.3)
