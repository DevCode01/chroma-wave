# chroma-wave 🌈

**Animated colour-wave generator for your terminal.** Zero dependencies — pure C + ANSI escape codes.

Watch smooth gradients, expanding rings, plasma clouds, and rainbow bands flow across your terminal in 24‑bit colour. Uses Unicode half‑blocks (▀) for double vertical resolution.

## Features

- 4 animation modes: `wave`, `radial`, `plasma`, `rainbow`
- 9 speed levels
- 24‑bit true colour with accurate HSL→RGB conversion
- Alt‑screen mode — restores your terminal on exit
- No external libraries, no ncurses — works anywhere with a colour terminal

## Quick Start

```
gcc -O2 -o chroma-wave chroma-wave.c -lm
./chroma-wave
```

Press **Ctrl‑C** to exit.

## Usage

```
./chroma-wave [mode] [speed]
```

| Mode      | Description                      |
|-----------|----------------------------------|
| `wave`    | Travelling sine waves in hue     |
| `radial`  | Expanding rings from centre      |
| `plasma`  | Perlin‑like organic patterns     |
| `rainbow` | Smooth horizontal colour sweep   |

Speed is 1 (slowest) to 9 (fastest), default 3.

**Examples:**

```
./chroma-wave plasma 5     # swirling plasma at medium speed
./chroma-wave radial 2     # slow expanding rings
./chroma-wave rainbow 7    # fast rainbow sweep
```

## Screenshot

```
▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀
▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀
▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀
... (but in full 24‑bit colour!) ...
 mode: wave  |  speed 3  |  Ctrl-C to exit
```

Run it yourself to see the real colours — each pixel is a different hue.

## How It Works

1. Detects terminal size with `TIOCGWINSZ`
2. For each half‑block position, computes a colour using HSL based on (x, y, frame)
3. Renders the upper half in foreground colour, lower half in background, joined with `▀`
4. Loops with `nanosleep()` for smooth animation
5. Signal handler (`SIGINT`/`SIGTERM`) restores the terminal cleanly

## License

MIT — do whatever you want with it.