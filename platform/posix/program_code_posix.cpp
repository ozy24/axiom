// The stock game is a Windows program, so there is nothing to change here.
#include "platform/program_code.h"

uint8_t *Platform_ProgramImage(size_t &size)
{
	size = 0;
	return nullptr;
}

bool Platform_WriteCode(uint8_t *, const void *, size_t)
{
	return false;
}

void *Platform_LoadedFunction(const char *, const char *)
{
	return nullptr;
}

std::filesystem::path Platform_UserFolder()
{
	return {};
}
