#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>
#include <string.h>
#include <time.h>
#include <fluidsynth.h>

static fluid_settings_t     *st;
static fluid_synth_t        *sy;
static fluid_audio_driver_t *ad;
static fluid_player_t       *pl;
static double       initial_bpm;

int init() {
    st = new_fluid_settings();
    fluid_settings_setstr(st, "audio.driver", "pulseaudio");
    fluid_settings_setint(st, "synth.reverb.active", 0);

    sy = new_fluid_synth(st);
    int sf2id = fluid_synth_sfload(sy, "game.sf2", 0);

    ad = new_fluid_audio_driver(st, sy);

    pl = new_fluid_player(sy);

    fluid_player_add(pl, "game.mid");
    fluid_player_set_loop(pl, -1);
    initial_bpm = fluid_player_get_bpm(pl);
}

void playSong() {
    fluid_player_play(pl);
}

void addBpm() {
    fluid_player_set_tempo(pl, FLUID_PLAYER_TEMPO_EXTERNAL_BPM, fluid_player_get_bpm(pl) + 5.00);
}

void stopSong() {
    fluid_player_stop(pl);
    fluid_player_seek(pl, 0);
    fluid_player_set_tempo(pl, FLUID_PLAYER_TEMPO_EXTERNAL_BPM, initial_bpm);
}

int main() {
    printf("\n\nDo you want to play? [Y/N]: ");
    int c = getchar();
    while (getchar() != '\n');
    if (toupper(c) == 'N') { return 0; }

    init();
    playSong();

    struct termios oldt, newt;
    tcgetattr(0, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    newt.c_cc[VMIN] = 0;
    newt.c_cc[VTIME] = 0;
    tcsetattr(0, TCSANOW, &newt);

    char *items[] = {"banana", "hamburger", "doritos", "sleepin",
                     "shit", "wtf", "hello", "heehee", "runaway",
                     "nano", "main", "fast", "higuera", "guanaco",
                     "youtuber", "asmr", "contenido audiovisual",
                     "adaoquimeyojeda", "i woke up in a new bugati",
                     "i love u miku", "chiguagua", "mewing", "hola",
                     "chile", "mexico", "españa",
                     "esternocleidomastoideo"};
    int n = sizeof(items) / sizeof(items[0]);
    srand(time(NULL));
    int prev = fluid_player_get_current_tick(pl);
    int score = 0;

    while (1) {
        char *item = items[rand() % n];
        double bpm = fluid_player_get_bpm(pl);
        struct timespec ts;
        clock_gettime(CLOCK_MONOTONIC, &ts);
        double deadline = ts.tv_sec + ts.tv_nsec / 1e9 + 16 * 60.0 / bpm;

        char input[100] = "";
        int len = 0, entered = 0, last_beats = -1;
        while (!entered) {
            int t = fluid_player_get_current_tick(pl);
            if (t < prev) { addBpm(); }
            prev = t;

            clock_gettime(CLOCK_MONOTONIC, &ts);
            double now = ts.tv_sec + ts.tv_nsec / 1e9;
            if (now >= deadline) break;

            int beats = (int)((deadline - now) * bpm / 60.0) + 1;
            if (beats > 16) beats = 16;
            if (beats != last_beats) {
                last_beats = beats;
                printf("\033[2J\033[HScore: %d\nType Fast!: %s\n[", score, item);
                for (int i = 0; i < 16; i++)
                    putchar(i < beats ? '#' : '-');
                printf("] %d\n%s", beats, input);
                fflush(stdout);
            }

            unsigned char key;
            if (read(0, &key, 1) == 1) {
                if (key == '\n' || key == '\r') entered = 1;
                else if (key == 127 && len > 0) {
                    input[--len] = '\0';
                    last_beats = -1;
                } else if (key >= 32 && len < 99) {
                    input[len++] = key;
                    input[len] = '\0';
                    last_beats = -1;
                    if (len == (int)strlen(item)) entered = 1;
                }
            }
            usleep(10000);
        }

        if (!entered || strcmp(input, item) != 0) {
            printf("\nUh, oh!\nScore: %d\n", score);
            break;
        }
        score += strlen(item) * 100;
        addBpm();
    }

    tcsetattr(0, TCSANOW, &oldt);
    return 0;
}
