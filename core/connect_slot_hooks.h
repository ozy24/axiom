// The hook into id's code for core/connect_slot.h.
#pragma once

#include <cstddef>

struct edict_t;

// From ClientChooseSlot, before a slot is chosen for a player who isn't a bot.
void Core_ConnectSlot_Release(const char *userinfo, const char *social_id, edict_t **ignore, size_t num_ignore);
