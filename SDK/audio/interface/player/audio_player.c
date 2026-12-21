#include "jlstream.h"


struct audio_player {
    struct jlstream *stream;
};


static void audio_player_callback(void *private_data, int event)
{
    struct audio_player *player = (struct audio_player *)private_data;

    switch (event) {
    case STREAM_EVENT_START:
        break;
    }
}

void *audio_player_open(u16 pipeline_uuid, u16 source_uuid, enum stream_scene scene)
{
    int err;
    struct audio_player *player;

    player = zalloc(sizeof(*player));
    if (!player) {
        return NULL;
    }

    player->stream = jlstream_pipeline_parse(pipeline_uuid, source_uuid);
    if (!player->stream) {
        printf("create audio stream faild\n");
        free(player);
        return NULL;
    }

    jlstream_set_scene(player->stream, scene);
    jlstream_set_callback(player->stream, player, audio_player_callback);

    err = jlstream_start(player->stream);
    if (err) {
        jlstream_release(player->stream);
        free(player);
        return NULL;
    }

    return player;
}

void audio_player_close(void *_player)
{
    struct audio_player *player = (struct audio_player *)_player;

    if (!player) {
        return;
    }
    if (player->stream) {
        jlstream_stop(player->stream, 50);
        jlstream_release(player->stream);
    }
    free(player);
    jlstream_event_notify(STREAM_EVENT_CLOSE_PLAYER, (int)"audio");
}

