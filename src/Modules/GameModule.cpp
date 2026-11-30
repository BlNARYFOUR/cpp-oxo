#include "DI/DIContainer.h"
#include "DI/DIModuleRegistry.h"
#include "Game/GameSession.h"
#include "Strategy/IMoveStrategy.h"
#include "Strategy/MinimaxMoveStrategy.h"
#include "Strategy/RandomMoveStrategy.h"
#include "Util/ConsoleLogger.h"
#include "Util/ILogger.h"

namespace {
	void configureGame(DIContainer& container)
	{
		container.bind<ILogger>().to<ConsoleLogger>().asSingleton();

		// Registration order is the order of the difficulty levels.
		container.bindMulti<IMoveStrategy>().to<RandomMoveStrategy>().to<MinimaxMoveStrategy>();

		// GameSession is not movable, so it is created by a factory instead of a type binding.
		container.bind<GameSession>().toFactory([](const DIContainer& c) -> std::shared_ptr<GameSession> {
			return std::make_shared<GameSession>(c.resolve<ILogger>(), c.resolveAll<IMoveStrategy>(), GameSettings());
		}).asSingleton();
	}

	const DIModuleRegistrar gameModule(configureGame);
}
