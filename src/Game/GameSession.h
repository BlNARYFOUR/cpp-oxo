#ifndef OxoGameSessionH
#define OxoGameSessionH

#include "Game/Board.h"
#include "Game/GameSettings.h"
#include "Game/GameStatus.h"
#include "Game/Mark.h"
#include "Strategy/IMoveStrategy.h"
#include "Util/ILogger.h"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

// One game of OXO: a human (X, moves first) against the computer (O).
//
// The computer's move is calculated on a worker thread with AsyncResult. The result
// is applied by then() on the main thread, so the session itself needs no locking:
// create it and call it from the main thread only, and keep pumping the main-thread
// queue while the game runs.
class GameSession final
{
public:
	static constexpr Mark HUMAN = Mark::x;
	static constexpr Mark COMPUTER = Mark::o;

	// The strategies are the selectable difficulty levels, in order.
	GameSession(
		std::shared_ptr<ILogger> logger,
		std::vector<std::shared_ptr<IMoveStrategy>> strategies,
		GameSettings settings);

	GameSession(const GameSession&) = delete;
	GameSession& operator=(const GameSession&) = delete;
	GameSession(GameSession&&) = delete;
	GameSession& operator=(GameSession&&) = delete;
	~GameSession() = default;

	const Board& board() const;
	GameStatus status() const;

	// True while the human may click: game running, computer idle and not failed.
	bool isHumanTurn() const;
	bool isThinking() const;

	// Empty unless the computer's move failed; restart() clears it.
	const std::string& errorMessage() const;

	// Returns false if it is not the human's turn or the cell is unavailable.
	bool playHumanMove(int cell);

	// Discards the board. A computer move still being calculated is ignored when it arrives.
	void restart();

	void nextDifficulty();
	std::string difficultyName() const;

private:
	void startComputerMove();
	void applyComputerMove(std::uint64_t moveGeneration, int cell);
	void failComputerMove(std::uint64_t moveGeneration, const std::string& message);

	std::shared_ptr<ILogger> logger;
	std::vector<std::shared_ptr<IMoveStrategy>> strategies;
	GameSettings settings;
	Board currentBoard;
	std::size_t difficulty = 0;
	std::uint64_t generation = 0;
	bool thinking = false;
	std::string error;

	// Callbacks hold a weak_ptr to this token and do nothing once the session is gone.
	std::shared_ptr<int> lifetime = std::make_shared<int>(0);
};

#endif
