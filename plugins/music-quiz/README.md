# Music Quiz - Rockbox Y1 Plugin

A music trivia game that uses your Rockbox music library to test your knowledge.

## Game Concept

The game picks random tracks from your Rockbox database, plays a short clip,
and challenges you to identify the artist, title, or both. The faster you
answer correctly, the more points you earn. Build streaks for bonus multipliers!

## Controls

| Input | Action |
|-------|--------|
| Scroll Wheel | Select answer from options |
| Center Button | Confirm answer / skip to answering |
| Menu Button | Return to menu / pause |

## Difficulty Levels

| Level | Clip Duration | Question Type | Score Multiplier |
|-------|--------------|---------------|-----------------|
| Easy | 30 seconds | Artist only | 1x |
| Medium | 20 seconds | Artist + Title | 2x |
| Hard | 10 seconds | Title only | 3x |
| Expert | 5 seconds | Title + Year | 5x |

## Features (Planned)

- [ ] Random track selection from Rockbox tagcache
- [ ] Audio clip playback with configurable duration
- [ ] Multiple choice answers (4-6 options)
- [ ] Score streaks and speed bonuses
- [ ] Per-difficulty high scores
- [ ] Configurable question count (5/10/20/50)

## Building

```bash
cd plugins/music-quiz
make
```

## TODO

- Implement tagcache random track selection
- Add proper audio clip seeking/playback
- Implement option generation (avoid duplicates)
- Add year metadata support for Expert mode
- Add sound effects for correct/wrong answers
- Add save/resume support for long games
- Optimize database queries for large libraries

## API Dependencies

- `rb->tagcache_get_random()` - Track selection
- `rb->tagcache_get_artist()` - Metadata extraction
- `rb->tagcache_get_title()` - Metadata extraction
- `rb->audio_play()` - Clip playback
- `rb->audio_ff_rewind()` / seek - Position clip

## Estimated Completion

1 week (see masterplan section 4.3)
