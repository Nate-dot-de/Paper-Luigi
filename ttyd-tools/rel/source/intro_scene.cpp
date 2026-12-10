#include "mod.h"
#include "patch.h"
#include "console.h"
#include "evt_cmd.h"

#include <ttyd/seq_mapchange.h>
#include <ttyd/evtmgr.h>
#include <ttyd/evt_msg.h>
#include <ttyd/evt_mario.h>

#include <cstring>
#include <ttyd/evt_npc.h>

#if TTYD_US

namespace mod {

using namespace ttyd::evt_msg;
using namespace ttyd::evt_npc;

// Switches: 1 = on, 0 = off
ConIntVar map_readout("map_readout", 1);
ConIntVar intro_scene("intro_scene", 1);

// Safety net: give up waiting after this many calls
static const int kMaxWaitFrames = 10800;

// State shared by both hooks. Hook 1 resets it on every map change.
static bool gInPrologueHouse = false; // true during the post-letter house visit
static bool gSceneStarted = false;
static bool gScenePlayed = false;
static int gSceneThread = -1;
static int gWaitedFrames = 0;

EVT_BEGIN(intro_messages)
// --- Staging test: Luigi steps forward ---
USER_FUNC(evt_npc_set_anim, PTR("ルイージ"), PTR("L_6"))
USER_FUNC(evt_npc_move_position, PTR("ルイージ"), -22, -275, 0, FLOAT(80), 1)
USER_FUNC(evt_npc_set_anim, PTR("ルイージ"), PTR("L_5"))
WAIT_MSEC(500)
// --- Dialogue ---
USER_FUNC(evt_msg_print, 0, PTR("n_pro_6"), 0, 0)
USER_FUNC(evt_msg_print, 0, PTR("n_pro_6a"), 0, 0)
USER_FUNC(evt_msg_print, 0, PTR("n_pro_7"), 0, 0)
USER_FUNC(evt_msg_print, 0, PTR("n_pro_8"), 0, 0)
USER_FUNC(evt_msg_print, 0, PTR("n_pro_9"), 0, 0)
USER_FUNC(evt_msg_print, 0, PTR("n_pro_10"), 0, 0)
USER_FUNC(evt_msg_print, 0, PTR("n_pro_11"), 0, 0)
USER_FUNC(evt_msg_print, 0, PTR("n_pro_12"), 0, 0)
USER_FUNC(evt_msg_print, 0, PTR("n_pro_13"), 0, 0)
USER_FUNC(evt_msg_print, 0, PTR("n_pro_14"), 0, 0)
USER_FUNC(evt_msg_print, 0, PTR("n_pro_15"), 0, 0)
USER_FUNC(evt_msg_print, 0, PTR("n_pro_16"), 0, 0)
USER_FUNC(evt_msg_print, 0, PTR("n_pro_17"), 0, 0)
USER_FUNC(evt_msg_print, 0, PTR("n_pro_18"), 0, 0)
USER_FUNC(evt_msg_print, 0, PTR("n_pro_19"), 0, 0)
RETURN()
EVT_END()

// Could this number be an address inside the GameCube's 24 MB of RAM?
static bool looksLikePointer(int32_t value)
{
	uint32_t v = (uint32_t)value;
	return v >= 0x80000000 && v < 0x81800000;
}

void (*gTrampoline_seq_mapChangeMain)(ttyd::seqdrv::SeqInfo *);
int32_t (*gTrampoline_evt_mario_set_pose)(ttyd::evtmgr::EvtEntry *, bool);

MOD_INIT_FUNCTION()
{
	// Hook 1: watch map loads, reset our state, and note when we are in the house
	gTrampoline_seq_mapChangeMain = patch::hookFunction(
		ttyd::seq_mapchange::seq_mapChangeMain,
		[](ttyd::seqdrv::SeqInfo *info)
		{
			static int lastState = -1;

			if ((int)info->state != lastState)
			{
				lastState = (int)info->state;
				if (map_readout.value > 0)
				{
					gConsole->logError("mapChange state %d  %s  %s\n", (int)info->state,
						info->mapName ? info->mapName : "(null)",
						info->beroName ? info->beroName : "(null)");
				}
			}

			if (info->state == 0)
			{
				gSceneStarted = false;
				gScenePlayed = false;
				gSceneThread = -1;
				gWaitedFrames = 0;
			}

			if (info->state == 7)
			{
				gInPrologueHouse = info->mapName && info->beroName
					&& !strcmp(info->mapName, "aaa_00")
					&& !strcmp(info->beroName, "prologue2");
			}

			gTrampoline_seq_mapChangeMain(info);
		});

	// Hook 2: just before vanilla starts its map part, run our scene first
	gTrampoline_evt_mario_set_pose = patch::hookFunction(
		ttyd::evt_mario::evt_mario_set_pose,
		[](ttyd::evtmgr::EvtEntry *evt, bool isFirstCall) -> int32_t
		{
			// Cheap checks first, so every other use of this function is untouched
			if (intro_scene.value > 0 && gInPrologueHouse && !gScenePlayed)
			{
				int32_t *args = (int32_t *)evt->currentCommandArguments;

				if (isFirstCall && map_readout.value > 0 && looksLikePointer(args[0]))
					gConsole->logError("set_pose %.20s\n", (const char *)args[0]);

				bool isCatchPoint = looksLikePointer(args[0])
					&& !strcmp((const char *)args[0], "M_L_3");

				if (isCatchPoint)
				{
					if (!gSceneStarted)
					{
						gSceneStarted = true;
						auto *entry = ttyd::evtmgr::evtEntry((void *)intro_messages, 10, 0);
						if (entry)
							gSceneThread = entry->threadId;

						gConsole->logError("started scene, thread %d\n", gSceneThread);
					}

					bool stillRunning = gSceneThread >= 0
						&& ttyd::evtmgr::evtCheckID(gSceneThread);

					if (stillRunning && gWaitedFrames < kMaxWaitFrames)
					{
						++gWaitedFrames;
						return 0; // "call me again next frame"
					}

					gScenePlayed = true;
					gConsole->logError("scene done after %d calls\n", gWaitedFrames);
					return gTrampoline_evt_mario_set_pose(evt, true);
				}
			}

			return gTrampoline_evt_mario_set_pose(evt, isFirstCall);
		});
}

}

#endif