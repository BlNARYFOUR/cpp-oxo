#ifndef OxoIMoveStrategyH
#define OxoIMoveStrategyH

#include "Game/Board.h"
#include "Game/Mark.h"
#include <string>

// Chooses the computer's move. chooseMove() runs on a worker thread, so
// implementations must only use the board copy they are given and their own
// state; they must not touch UI objects or the DI container.
class IMoveStrategy
{
public:
	IMoveStrategy() = default;
	IMoveStrategy(const IMoveStrategy&) = default;
	IMoveStrategy& operator=(const IMoveStrategy&) = default;
	IMoveStrategy(IMoveStrategy&&) = default;
	IMoveStrategy& operator=(IMoveStrategy&&) = default;
	virtual ~IMoveStrategy() = default;

	virtual std::string name() const = 0;

	// Returns the chosen empty cell. Throws std::invalid_argument when the board has no empty cell.
	virtual int chooseMove(const Board& board, Mark player) const = 0;
};

#endif
