#include "App/OxoWindow.h"
#include "DI/CompositionRoot.h"
#include "Game/GameSession.h"
#include "Threading/MainThreadQueue.h"
#include <cstdlib>
#include <exception>
#include <iostream>

int main()
{
	try {
		// The thread that initializes the queue is the one that pumps it: this thread.
		MainThreadQueue::initialize();

		// Resolve on the main thread; the computer's worker threads never touch the container.
		const auto session = appInjector().resolve<GameSession>();

		OxoWindow window(session);
		window.run();

		return EXIT_SUCCESS;
	} catch (const std::exception& e) {
		std::cerr << e.what() << '\n';

		return EXIT_FAILURE;
	}
}
