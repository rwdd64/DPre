#ifndef DPRE_H
# define DPRE_H

# include <stdlib.h>
# include <stdbool.h>
# include <stdint.h>

# define MAX_BUTTONS 2
# define MAX_BUTTON_LABEL 32
# define MAX_BUTTON_URL 512

typedef enum {
    HANDSHAKE,
    FRAME,
    CLOSE,
    PING,
    PONG
} DPre_PacketOpCode;

typedef struct {
    char *data;
    size_t size;
} DPre_Packet;

typedef enum {
    PLAYING,
    STREAMING,
    LISTENING,
    WATCHING,
    CUSTOM,
    COMPETING,
} DPre_PresenceType;

// NAME is actually 0 when sending the data
typedef enum {
    DEFAULT = 0,
    NAME,
    STATE,
    DETAILS,
} DPre_PresenceDisplayType;

typedef enum {
    INSTANCE = 1 << 0,
    JOIN = 1 << 1,
    SPECTATE = 1 << 2,
    JOIN_REQUEST = 1 << 3,
    SYNC = 1 << 4,
    PLAY = 1 << 5,
    PARTY_PRIVACY_FRIENDS = 1 << 6,
    PARTY_PRIVACY_VOICE_CHANNEL = 1 << 7,
    EMBEDDED = 1 << 8,
} DPre_PresenceFlags;

typedef struct {
    char label[MAX_BUTTON_LABEL];
    char url[MAX_BUTTON_URL];
} DPre_PresenceButton;

typedef struct {
    const char *name;
    DPre_PresenceType type;
    const char *url;
    int created_at;

    struct {
        time_t start;
        time_t end;
    } timestamps;

    uint64_t application_id;
    DPre_PresenceDisplayType display_type;
    const char *details;
    const char *details_url;
    const char *state;
    const char *state_url;

    struct {
        const char *name;
        uint64_t id;
        bool animated;
    } emoji;

    union {
        bool exists;
        struct {
            const char *id;
            struct {
                int current_size;
                int max_size;
            } size;
        };
    } party;

    union {
        bool exists;
        struct {
            const char *large_image;
            const char *large_text;
            const char *large_url;
            const char *small_image;
            const char *small_text;
            const char *small_url;
            const char *invite_cover_image;
        };
    } assets;

    union {
        bool exists;
        struct {
            const char *join;
            const char *spectate;
            const char *match;
        };
    } secrets;

    bool instance;
    DPre_PresenceFlags flags;
    DPre_PresenceButton buttons[MAX_BUTTONS];
} DPre_Presence;

#define DPRE void*

DPRE DPre_Connect(const char *client_id);
void DPre_Disconnect(DPRE dpre);
bool DPre_PresenceUpdate(DPRE dpre, DPre_Presence *presence);

#endif // DPRE_H
