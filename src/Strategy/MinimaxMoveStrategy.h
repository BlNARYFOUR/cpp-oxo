#ifndef OxoMinimaxMoveStrategyH
#define OxoMinimaxMoveStrategyH

#include "Strategy/IMoveStrategy.h"

// Hard difficulty: exhaustive search, so it never loses. Ties between equally
// good moves are broken randomly to vary the games.
class MinimaxMoveStrategy final : public IMoveStrategy
{
public:
	std::string name() const override;
	int chooseMove(const Board& board, Mark player) const override;

private:
	static int negamax(const Board& board, Mark toMove, int depth);
};

#endif
