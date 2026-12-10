
#include "mod.h"
#include "console.h"
#include "evt_cmd.h"

#include <ttyd/evtmgr.h>
#include <ttyd/evt_msg.h>
#if TTYD_US
namespace mod
{

	using namespace ttyd::evt_msg;

	EVT_BEGIN(test_scene)
	USER_FUNC(evt_msg_print, 0, PTR("pro_01"), 0, 0)
	RETURN()
	EVT_END()

	ConCommand scene_test("scene_test", [](const char *args)
						  { ttyd::evtmgr::evtEntry((void *)test_scene, 10, 0); });

}
#endif
