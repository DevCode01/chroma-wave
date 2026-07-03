#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>
#include <math.h>
#include <string.h>
#include <sys/ioctl.h>

#define HOME "\033[H"
#define HIDE "\033[?25l"
#define SHOW "\033[?25h"
#define RESET "\033[0m"

static volatile int keep_running = 1;

static void sighandler(int sig) {
    (void)sig;
    keep_running = 0;
}

int main(void) {
    return 0;
}