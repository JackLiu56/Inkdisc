#ifndef INK_TEST_COMMON_H
#define INK_TEST_COMMON_H

#include <assert.h>
#include "reader.h"
#include "engine.h"
#include "audio_backend.h"
#include "track_info.h"
#include "paint.h"
#include "screen.h"
#include "settings.h"
#include "player_ui.h"
#include "music.h"
#include "battery.h"
#include "storage.h"
#include "audio.h"

extern uint32_t sim_time;
void render(const char *path);
void check_music(void);
void check_jump(void);
void check_motion(void);
void check_browser(void);
void check_song_scroll(void);
void check_audio(void);
void check_migration(void);

#endif
