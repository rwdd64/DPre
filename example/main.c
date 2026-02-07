#include <stdio.h>

#include "../dpre.h"

#define CLIENT_ID "1467194209994805353"

int main(int argc, char *argv[])
{
    DPRE dpre = DPre_Connect(CLIENT_ID);
    if (dpre == NULL) {
        return 1;
    }

    printf("DPre: %p\n", dpre);

    DPre_Presence presence = {
        .name = "Name",
        .state = "State",
        .details = "Details",
        .assets = {
            .large_image = "reaper",
            .large_text = "Large Text",
        },
        .buttons = {
            {
                .label = "Label",
                .url = "https://www.github.com/rwdd64"
            },
            {
                .label = "Anotha one",
                .url = "https://www.youtube.com"
            }
        },
    };

    DPre_PresenceUpdate(dpre, &presence);

    while (true);

    DPre_Disconnect(dpre);

    return 0;
}
