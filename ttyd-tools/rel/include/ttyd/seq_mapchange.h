#pragma once

#include "seqdrv.h"

#include <cstdint>

namespace ttyd::seq_mapchange {

extern "C" {

void seq_mapChangeMain(seqdrv::SeqInfo *info);

}

}
