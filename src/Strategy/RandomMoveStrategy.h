#ifndef OxoRandomMoveStrategyH
#define OxoRandomMoveStrategyH

#include "Strategy/IMoveStrategy.h"

// Easy difficulty: plays any empty cell.
class RandomMoveStrategy final : public IMoveStrategy
{
public:
	std::string name() const override;
	int chooseMove(const Board& board, Mark player) const override;
};

#endif
