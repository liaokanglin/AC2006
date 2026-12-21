#ifndef AUDIO_PLAYER_H
#define AUDIO_PLAYER_H

#include "jlstream.h"



void *audio_player_open(u16 pipeline_uuid, u16 source_uuid, enum stream_scene scene);

void audio_player_close(void *_player);

#endif
