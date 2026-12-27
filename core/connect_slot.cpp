#include "core/connect_slot.h"

std::vector<size_t> Core_ConnectSlot_Abandoned(const std::vector<ConnectSlot> &slots, std::string_view social_id,
                                               std::string_view name, std::string_view address)
{
	std::vector<size_t> found;
	if (social_id.empty() || address.empty() || address == "null address")
		return found;
	for (size_t i = 0; i < slots.size(); ++i)
	{
		const ConnectSlot &slot = slots[i];
		if (slot.connected && !slot.begun && !slot.bot && !slot.taken && slot.social_id == social_id &&
		    slot.name == name && slot.address == address)
			found.push_back(i);
	}
	return found;
}
