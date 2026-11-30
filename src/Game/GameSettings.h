#ifndef OxoGameSettingsH
#define OxoGameSettingsH

#include <chrono>

struct GameSettings
{
	// Artificial pause so the "computer is thinking" state is visible; the search itself is instant.
	std::chrono::milliseconds computerThinkTime{400};
};

#endif
