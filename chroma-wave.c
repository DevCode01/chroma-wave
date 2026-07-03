/*
 * chroma-wave — terminal colour-wave animation in pure C
 *
 * Renders animated gradients, sine waves, plasma and radial
 * patterns using 24‑bit ANSI colour + Unicode half‑blocks for
 * double vertical resolution.  No external dependencies.
 *
 * Usage:  ./chroma-wave [mode] [speed]
 *   mode  = wave | radial | plasma | rainbow   (default: wave)
 *   speed = 1–9                                 (default: 3)
 *
 * Build:  gcc -O2 -o chroma-wave chroma-wave.c
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>
#include <math.h>
#include <string.h>
#include <sys/ioctl.h>

/* ── ANSI helpers ─────────────────────────────────────────── */
#define HOME      "\033[H"
#define HIDE      "\033[?25l"
#define SHOW      "\033[?25h"
#define BOLD      "\033[1m"
#define RESET     "\033[0m"
#define BG(R,G,B) "\033[48;2;%d;%d;%dm", (R), (G), (B)
#define FG(R,G,B) "\033[38;2;%d;%d;%dm", (R), (G), (B)
#define COL256(I) "\033[38;5;%dm", (I)

static volatile int keep_running = 1;

static void sighandler(int sig) {
    (void)sig;
    keep_running = 0;
}

/* ── colour helpers ────────────────────────────────────────── */

/* HSL → RGB   (h 0–360, s/l 0–1) */
static void hsl2rgb(double h, double s, double l,
                    int *r, int *g, int *b) {
    double c = (1.0 - fabs(2.0 * l - 1.0)) * s;
    double x = c * (1.0 - fabs(fmod(h / 60.0, 2.0) - 1.0));
    double m = l - c / 2.0;
    double r1, g1, b1;
    if      (h <  60.0) { r1 = c; g1 = x; b1 = 0.0; }
    else if (h < 120.0) { r1 = x; g1 = c; b1 = 0.0; }
    else if (h < 180.0) { r1 = 0.0; g1 = c; b1 = x; }
    else if (h < 240.0) { r1 = 0.0; g1 = x; b1 = c; }
    else if (h < 300.0) { r1 = x; g1 = 0.0; b1 = c; }
    else                { r1 = c; g1 = 0.0; b1 = x; }
    *r = (int)((r1 + m) * 255.0 + 0.5);
    *g = (int)((g1 + m) * 255.0 + 0.5);
    *b = (int)((b1 + m) * 255.0 + 0.5);
}

/* Return (x,y) → colour components for a given mode + frame t */
typedef struct { double h, s, l; } HSL;

static HSL colour_at(int mode, int x, int y, int w, int h, double t) {
    HSL c = {0};
    double u = (double)x / w, v = (double)y / h;

    switch (mode) {
    case 0: { /* wave — travelling sine */
        double d = sin(u * 8.0 + t) * 0.4 + cos(v * 6.0 - t * 0.7) * 0.4 + 0.2;
        double a = atan2(v - 0.5, u - 0.5) * 180.0 / M_PI + 180.0;
        c.h = fmod(a + t * 40.0, 360.0);
        c.s = 0.85; c.l = 0.5 + d * 0.35;
        break;
    }
    case 1: { /* radial — expanding rings */
        double dx = u - 0.5, dy = v - 0.5;
        double dist = sqrt(dx * dx + dy * dy);
        double angle = atan2(dy, dx) * 180.0 / M_PI + 180.0;
        c.h = fmod(angle + dist * 360.0 + t * 60.0, 360.0);
        c.s = 0.9;
        c.l = 0.4 + sin(dist * 15.0 - t * 3.0) * 0.3;
        break;
    }
    case 2: { /* plasma — perlin‑like */
        double p = sin(u * 12.0 + t) + cos(v * 10.0 - t * 1.3)
                 + sin((u + v) * 8.0 - t * 0.5) + cos((u - v) * 7.0 + t * 0.9);
        p = p / 4.0; /* normalize to ≈ -1..1 */
        double a = atan2(v - 0.5, u - 0.5) * 180.0 / M_PI + 180.0;
        c.h = fmod(a + t * 30.0 + p * 60.0, 360.0);
        c.s = 0.9;
        c.l = 0.35 + sin(u * 9.0 + t * 0.7) * 0.15 + p * 0.15;
        break;
    }
    case 3: { /* rainbow — smooth horizontal band */
        c.h = fmod(u * 360.0 + t * 30.0, 360.0);
        c.s = 0.9;
        c.l = 0.5 + sin(v * 6.0) * 0.2;
        break;
    }
    }
    return c;
}

/* ── main ──────────────────────────────────────────────────── */

int main(int argc, char **argv) {
    /* parse args */
    const char *modes[] = {"wave", "radial", "plasma", "rainbow"};
    int mode = 0, speed = 3;
    if (argc > 1) {
        for (int i = 0; i < 4; i++)
            if (strcmp(argv[1], modes[i]) == 0) { mode = i; break; }
    }
    if (argc > 2) speed = atoi(argv[2]);
    if (speed < 1) speed = 1;
    if (speed > 9) speed = 9;

    signal(SIGINT,  sighandler);
    signal(SIGTERM, sighandler);

    printf("%s%s%s", HIDE, HOME, "\033[?1049h"); /* alt screen */

    struct timespec ts = {0, 100000000 / speed}; /* ~100ms / speed */
    double t = 0.0;

    while (keep_running) {
        struct winsize ws;
        int rows = 24, cols = 80;
        if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0) {
            rows = ws.ws_row;
            cols = ws.ws_col;
        }

        /* each row is a half‑block: upper / lower pixel */
        printf("%s", HOME);

        for (int y = 0; y < rows; y++) {
            for (int x = 0; x < cols; x++) {
                HSL top = colour_at(mode, x, y * 2,     cols, rows * 2, t);
                HSL bot = colour_at(mode, x, y * 2 + 1, cols, rows * 2, t);
                int r1, g1, b1, r2, g2, b2;
                hsl2rgb(top.h, top.s, top.l, &r1, &g1, &b1);
                hsl2rgb(bot.h, bot.s, bot.l, &r2, &g2, &b2);

                /* ▀ upper colour on foreground, lower colour on background */
                printf("\033[38;2;%d;%d;%d;48;2;%d;%d;%dm▀", r1, g1, b1, r2, g2, b2);
            }
            printf("\033[0m\n");
        }

        printf("\033[0m%s mode: %s  |  speed %d  |  Ctrl-C to exit %s",
               BOLD, modes[mode], speed, RESET);
        fflush(stdout);

        t += 0.04 * speed;
        nanosleep(&ts, NULL);
    }

    printf("%s%s", SHOW, "\033[?1049l"); /* restore screen */
    return 0;
}