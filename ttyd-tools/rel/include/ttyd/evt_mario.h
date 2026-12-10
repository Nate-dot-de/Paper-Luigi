#pragma once

#include <cstdint>

#include "evtmgr.h"

namespace ttyd::evt_mario {

extern "C" {

// evt_mario_set_pose(char *poseName)
EVT_DECLARE_USER_FUNC(evt_mario_set_pose, 1)

}

}
