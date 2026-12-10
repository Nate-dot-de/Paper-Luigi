#pragma once

#include <cstdint>

#include "evtmgr.h"
#include <ttyd/evt_msg.h>
namespace ttyd::evt_msg {

extern "C" {

// evt_msg_print(int32_t unk0, char *msgKey, int32_t unk2, char *npcName)
EVT_DECLARE_USER_FUNC(evt_msg_print, 4)

}

}
