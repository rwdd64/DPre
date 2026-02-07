#include <assert.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/un.h>
#include <uuid/uuid.h>

#include "dpre.h"
#include "json.h"

typedef struct {
    const char *client_id;
    int sockfd;
} DPre;

static char *get_pipe_path(int pipe_idx)
{
    char *env_vars[] = {
        "XDG_RUNTIME_DIR",
        "TMPDIR",
        "TMP",
        "TEMP",
    };

    int env_vars_length = sizeof env_vars / sizeof env_vars[0];

    char *runtime_path;
    for (int i = 0; i < env_vars_length; ++i) {
        runtime_path = getenv(env_vars[i]);
        if (runtime_path) {
            goto found;
        }
    }
    return NULL;

found:
    {}
    size_t pipe_path_cap = 2048;

    char *pipe_path = malloc(pipe_path_cap * sizeof(char));
    memset(pipe_path, 0, pipe_path_cap);
    snprintf(
        pipe_path,
        pipe_path_cap - 1,
        "%s/discord-ipc-%d",
        runtime_path, pipe_idx);

    return pipe_path;
}

static void generate_uuid(char out[UUID_STR_LEN])
{
    uuid_t binuuid;
    uuid_generate_random(binuuid);

    uuid_unparse_lower(binuuid, out);
}

static DPre_Packet packet_new(
    DPre_PacketOpCode op,
    void *data,
    size_t data_length)
{
    DPre_Packet packet = {0};
    packet.size = data_length + 2 * sizeof(int);

    packet.data = malloc(packet.size);
    memset(packet.data, 0, packet.size);

    int i = 0;
    for (int j = 0; j < sizeof(int); ++j) {
        packet.data[i++] = (op >> (j * 8)) & 0xFF;
    }

    for (int j = 0; j < sizeof(int); ++j) {
        packet.data[i++] = (data_length >> (j * 8)) & 0xFF;
    }

    memcpy(packet.data + 2 * sizeof(int), data, data_length);
    return packet;
}

static void packet_free(DPre_Packet *packet)
{
    free(packet->data);
}

static int socket_connect()
{
    char *pipe_path = get_pipe_path(0);

    int sockfd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sockfd == -1) {
        printf("Could not create socket\n");
        return -1;
    }

    struct sockaddr_un addr = {0};
    addr.sun_family = AF_UNIX;
    memcpy(&addr.sun_path, pipe_path, sizeof(addr.sun_path) - 1);
    free(pipe_path);

    if (connect(sockfd, (struct sockaddr *)&addr, sizeof addr) == -1) {
        printf("Could not connect to socket\n");
        return -1;
    }

    return sockfd;
}

static bool send_handshake(DPre *ctx)
{
    char nonce[UUID_STR_LEN] = {0};
    generate_uuid(nonce);

    char data[2048] = {0};

    int data_length = snprintf(
        data,
        sizeof(data) - 1,
        "{\"nonce\":\"%s\",\"v\":%d,\"client_id\":\"%s\"}",
        nonce, 1, ctx->client_id);

    DPre_Packet packet = packet_new(HANDSHAKE, data, data_length);

    if (send(ctx->sockfd, packet.data, packet.size, 0) == -1) {
        printf("Could not send handshake\n");
        return false;
    }

    printf("Sent handshake!\n");

    packet_free(&packet);

    return true;
}

void DPre_Disconnect(DPRE p_dpre)
{
    DPre *dpre = p_dpre;

    if (dpre->sockfd != -1) {
        close(dpre->sockfd);
    }

    free(dpre);

    printf("Disconnected\n");
}

DPRE DPre_Connect(const char *client_id)
{
    DPre *dpre = malloc(sizeof *dpre);
    memset(dpre, 0, sizeof *dpre);

    dpre->client_id = client_id;

    dpre->sockfd = socket_connect();
    if (dpre->sockfd == -1) {
        return NULL;
    }

    if (!send_handshake(dpre)) {
        return NULL;
    }

    {
        char buffer[2048];
        memset(buffer, 0, sizeof buffer);
        int received = recv(dpre->sockfd, buffer, sizeof buffer, 0);

        assert(received > 0);
    }

    printf("Connected to Discord RPC\n");

    return dpre;
}

bool DPre_PresenceUpdate(DPRE p_dpre, DPre_Presence *presence)
{
    DPre *dpre = p_dpre;

    char nonce[UUID_STR_LEN] = {0};
    generate_uuid(nonce);

    JSON_Builder jb = {0};

    json_object_start(&jb);
        json_key(&jb, "nonce"); json_string(&jb, nonce);
        json_key(&jb, "cmd"); json_string(&jb, "SET_ACTIVITY");
        json_key(&jb, "args");
        json_object_start(&jb);
            json_key(&jb, "pid"); json_int(&jb, getpid());
            json_key(&jb, "activity");
            json_object_start(&jb);
                if (presence->name != NULL) {
                    json_key(&jb, "name");
                    json_string(&jb, presence->name);
                }

                json_key(&jb, "type"); json_int(&jb, presence->type);

                if (presence->timestamps.start || presence->timestamps.end) {
                    json_key(&jb, "timestamps");
                    json_object_start(&jb);
                        if (presence->timestamps.start) {
                            json_key(&jb, "start");
                            json_int(&jb, presence->timestamps.start);
                        }
                        if (presence->timestamps.end) {
                            json_key(&jb, "end");
                            json_int(&jb, presence->timestamps.end);
                        }
                    json_object_end(&jb);
                }

                if (presence->url != NULL) {
                    assert(presence->type == STREAMING);

                    json_key(&jb, "url");
                    json_string(&jb, presence->url);
                }

                json_key(&jb, "created_at"); json_int(&jb, time(NULL));

                if (presence->application_id) {
                    json_key(&jb, "application_id");
                    json_u64(&jb, presence->application_id);
                }

                if (presence->display_type != DEFAULT) {
                    json_key(&jb, "status_display_type");
                    json_int(&jb, presence->display_type - 1);
                }

                if (presence->details != NULL) {
                    json_key(&jb, "details");
                    json_string(&jb, presence->details);
                }
                if (presence->details_url != NULL) {
                    json_key(&jb, "details_url");
                    json_string(&jb, presence->details_url);
                }
                if (presence->state != NULL) {
                    json_key(&jb, "state");
                    json_string(&jb, presence->state);
                }
                if (presence->state_url != NULL) {
                    json_key(&jb, "state_url");
                    json_string(&jb, presence->state_url);
                }
                if (presence->emoji.name != NULL) {
                    json_key(&jb, "emoji");
                    json_object_start(&jb);
                        json_key(&jb, "name");
                        json_string(&jb, presence->emoji.name);

                        if (presence->emoji.id) {
                            json_key(&jb, "id");
                            json_u64(&jb, presence->emoji.id);
                        }
                        if (presence->emoji.animated) {
                            json_key(&jb, "animated");
                            json_u64(&jb, presence->emoji.animated);
                        }
                    json_object_end(&jb);
                }

                if (presence->party.exists) {
                    json_key(&jb, "party");
                    json_object_start(&jb);
                        if (presence->party.id != NULL) {
                            json_key(&jb, "id");
                            json_string(&jb, presence->party.id);
                        }
                        if (presence->party.size.current_size && presence->party.size.max_size) {
                            json_key(&jb, "size");
                            json_object_start(&jb);
                                json_key(&jb, "current_size");
                                json_int(&jb, presence->party.size.current_size);
                                json_key(&jb, "max_size");
                                json_int(&jb, presence->party.size.max_size);
                            json_object_end(&jb);
                        }
                    json_object_end(&jb);
                }

                if (presence->assets.exists) {
                    json_key(&jb, "assets");
                    json_object_start(&jb);
                        if (presence->assets.large_image != NULL) {
                            json_key(&jb, "large_image");
                            json_string(&jb, presence->assets.large_image);
                        }
                        if (presence->assets.large_text != NULL) {
                            json_key(&jb, "large_text");
                            json_string(&jb, presence->assets.large_text);
                        }
                        if (presence->assets.large_url != NULL) {
                            json_key(&jb, "large_url");
                            json_string(&jb, presence->assets.large_url);
                        }
                        if (presence->assets.small_image != NULL) {
                            json_key(&jb, "small_image");
                            json_string(&jb, presence->assets.small_image);
                        }
                        if (presence->assets.small_text != NULL) {
                            json_key(&jb, "small_text");
                            json_string(&jb, presence->assets.small_text);
                        }
                        if (presence->assets.small_url != NULL) {
                            json_key(&jb, "small_url");
                            json_string(&jb, presence->assets.small_url);
                        }
                        if (presence->assets.invite_cover_image != NULL) {
                            json_key(&jb, "invite_cover_image");
                            json_string(&jb, presence->assets.invite_cover_image);
                        }
                    json_object_end(&jb);
                }

                if (presence->secrets.exists) {
                    json_key(&jb, "secrets");
                    json_object_start(&jb);
                        if (presence->secrets.join != NULL) {
                            json_key(&jb, "join");
                            json_string(&jb, presence->secrets.join);
                        }

                        if (presence->secrets.spectate != NULL) {
                            json_key(&jb, "spectate");
                            json_string(&jb, presence->secrets.spectate);
                        }

                        if (presence->secrets.match != NULL) {
                            json_key(&jb, "match");
                            json_string(&jb, presence->secrets.match);
                        }
                    json_object_end(&jb);
                }
                if (presence->instance) {
                    json_key(&jb, "instance");
                    json_true(&jb);
                }

                if (presence->flags) {
                    json_key(&jb, "flags");
                    json_int(&jb, presence->flags);
                }

                if (presence->buttons[0].label[0] != 0) {
                    json_key(&jb, "buttons");
                    json_array_start(&jb);

                    for (size_t i = 0; i < MAX_BUTTONS; ++i) {
                        if (presence->buttons[i].label[0] == 0) continue;

                        json_object_start(&jb);
                            json_key(&jb, "label");
                            json_string_sized(&jb, presence->buttons[i].label, strnlen(presence->buttons[i].label, sizeof presence->buttons[i].label));
                            json_key(&jb, "url");
                            json_string_sized(&jb, presence->buttons[i].url, strnlen(presence->buttons[i].url, sizeof presence->buttons[i].url));
                        json_object_end(&jb);
                    }

                    json_array_end(&jb);
                }
            json_object_end(&jb);
        json_object_end(&jb);
    json_object_end(&jb);

    DPre_Packet packet = packet_new(FRAME, jb.sb.chars, jb.sb.length);

    if (send(dpre->sockfd, packet.data, packet.size, 0) == -1) {
        printf("Could not send rich presence update\n");
        return false;
    }

    printf("Rich presence updated!\n");

    for (int i = 0; i < packet.size; ++i) {
        printf("%c", packet.data[i]);
    }
    printf("\n");

    packet_free(&packet);

    char buffer[2048] = {0};
    ssize_t received = recv(dpre->sockfd, buffer, sizeof buffer, 0);

    assert(received > 0);
    for (int i = 0; i < received; ++i) {
        printf("%c", buffer[i]);
    }
    printf("\n");

    return true;
}
