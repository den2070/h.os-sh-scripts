/* sh_launcher: libretro-"ядро", которое не эмулирует игру, а запускает .sh через /bin/sh.
 * Собирается без libretro.h (нужные типы объявлены ниже). */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

#define EXPORT __attribute__((visibility("default")))
#define RETRO_API_VERSION 1
#define RETRO_REGION_NTSC 0

struct retro_game_info { const char *path; const void *data; size_t size; const char *meta; };
struct retro_system_info { const char *library_name, *library_version, *valid_extensions; bool need_fullpath, block_extract; };
struct retro_game_geometry { unsigned base_width, base_height, max_width, max_height; float aspect_ratio; };
struct retro_system_timing { double fps, sample_rate; };
struct retro_system_av_info { struct retro_game_geometry geometry; struct retro_system_timing timing; };

typedef bool    (*env_t)(unsigned, void *);
typedef void    (*video_t)(const void *, unsigned, unsigned, size_t);
typedef void    (*audio_t)(int16_t, int16_t);
typedef size_t  (*audio_batch_t)(const int16_t *, size_t);
typedef void    (*poll_t)(void);
typedef int16_t (*state_t)(unsigned, unsigned, unsigned, unsigned);

#define TMP_SCRIPT "/tmp/cubegm_run.sh"
#define LOG_FILE   "/tmp/sh_launcher.log"

static void run_script(const char *path)
{
    char dir[1024];
    strncpy(dir, path, sizeof(dir) - 1);
    dir[sizeof(dir) - 1] = 0;
    char *slash = strrchr(dir, '/');
    if (slash) { *slash = 0; } else { strcpy(dir, "."); }

    pid_t pid = fork();
    if (pid == 0) {
        /* вывод скрипта пишем в лог, чтобы можно было посмотреть ошибки */
        FILE *f = fopen(LOG_FILE, "w");
        if (f) { dup2(fileno(f), 1); dup2(fileno(f), 2); }
        if (chdir(dir) != 0) { /* остаёмся где были */ }
        execl("/bin/sh", "sh", path, (char *)NULL);
        _exit(127);
    } else if (pid > 0) {
        int st; waitpid(pid, &st, 0);
    }
}

EXPORT unsigned retro_api_version(void) { return RETRO_API_VERSION; }
EXPORT void retro_set_environment(env_t cb) { (void)cb; }
EXPORT void retro_set_video_refresh(video_t cb) { (void)cb; }
EXPORT void retro_set_audio_sample(audio_t cb) { (void)cb; }
EXPORT void retro_set_audio_sample_batch(audio_batch_t cb) { (void)cb; }
EXPORT void retro_set_input_poll(poll_t cb) { (void)cb; }
EXPORT void retro_set_input_state(state_t cb) { (void)cb; }
EXPORT void retro_init(void) {}
EXPORT void retro_deinit(void) {}

EXPORT void retro_get_system_info(struct retro_system_info *info)
{
    memset(info, 0, sizeof(*info));
    info->library_name = "SH Launcher";
    info->library_version = "1.0";
    info->valid_extensions = "sh";
    info->need_fullpath = true;
    info->block_extract = true;
}

EXPORT void retro_get_system_av_info(struct retro_system_av_info *info)
{
    memset(info, 0, sizeof(*info));
    info->geometry.base_width = info->geometry.max_width = 320;
    info->geometry.base_height = info->geometry.max_height = 240;
    info->geometry.aspect_ratio = 4.0f / 3.0f;
    info->timing.fps = 30.0;
    info->timing.sample_rate = 44100.0;
}

EXPORT void retro_set_controller_port_device(unsigned port, unsigned device) { (void)port; (void)device; }
EXPORT void retro_reset(void) {}
EXPORT void retro_run(void) {}
EXPORT size_t retro_serialize_size(void) { return 0; }
EXPORT bool retro_serialize(void *d, size_t s) { (void)d; (void)s; return false; }
EXPORT bool retro_unserialize(const void *d, size_t s) { (void)d; (void)s; return false; }
EXPORT void retro_cheat_reset(void) {}
EXPORT void retro_cheat_set(unsigned i, bool e, const char *c) { (void)i; (void)e; (void)c; }
EXPORT bool retro_load_game_special(unsigned t, const struct retro_game_info *g, size_t n) { (void)t; (void)g; (void)n; return false; }
EXPORT void retro_unload_game(void) {}
EXPORT unsigned retro_get_region(void) { return RETRO_REGION_NTSC; }
EXPORT void *retro_get_memory_data(unsigned id) { (void)id; return NULL; }
EXPORT size_t retro_get_memory_size(unsigned id) { (void)id; return 0; }

EXPORT bool retro_load_game(const struct retro_game_info *game)
{
    if (!game) return false;

    if (game->path && game->path[0]) {
        run_script(game->path);
    } else if (game->data && game->size) {
        /* запасной вариант: фронтенд отдал содержимое, а не путь */
        FILE *f = fopen(TMP_SCRIPT, "wb");
        if (!f) return false;
        fwrite(game->data, 1, game->size, f);
        fclose(f);
        run_script(TMP_SCRIPT);
    } else {
        return false;
    }
    /* false = "игра не загружена" -> фронтенд возвращается в меню */
    return false;
}
