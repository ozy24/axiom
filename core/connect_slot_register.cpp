// Engine-facing part of the slot give-back (core/connect_slot.h).
#include "g_local.h"

#include "core/connect_slot.h"
#include "core/connect_slot_hooks.h"

void ClientDisconnect(edict_t *ent);

namespace
{
std::string Name(const char *userinfo)
{
	char name[MAX_INFO_VALUE] = {0};
	gi.Info_ValueForKey(userinfo, "name", name, sizeof(name));
	return name;
}
} // namespace

void Core_ConnectSlot_Release(const char *userinfo, const char *social_id, edict_t **ignore, size_t num_ignore)
{
	if (!social_id || !*social_id)
		return;
	std::vector<ConnectSlot> slots(game.maxclients);
	for (size_t i = 0; i < slots.size(); ++i)
	{
		edict_t *ent = g_edicts + i + 1;
		const client_persistant_t &pers = game.clients[i].pers;
		ConnectSlot &slot = slots[i];
		slot.connected = pers.connected && ent->client;
		if (!slot.connected)
			continue;
		// Not pers.spawned: InitClientPersistant sets that at connect already.
		slot.begun = ent->inuse;
		slot.bot = (ent->svflags & SVF_BOT) != 0;
		for (size_t k = 0; k < num_ignore; ++k)
			slot.taken = slot.taken || ignore[k] == ent;
		slot.social_id = pers.social_id;
		slot.name = Name(pers.userinfo);
	}
	for (size_t i : Core_ConnectSlot_Abandoned(slots, social_id, Name(userinfo)))
	{
		gi.Com_PrintFmt("Player slot {} given back: {} is connecting again\n", i + 1, slots[i].name);
		ClientDisconnect(g_edicts + i + 1);
	}
}
