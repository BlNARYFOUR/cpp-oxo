#include "Strategy/RandomMoveStrategy.h"
#include <random>
#include <stdexcept>

std::string RandomMoveStrategy::name() const
{
	return "Easy";
}

int RandomMoveStrategy::chooseMove(const Board& board, const Mark) const
{
	const std::vector<int> cells = board.emptyCells();

	if (cells.empty()) {
		throw std::invalid_argument("The board has no empty cell.");
	}

	std::random_device device;
	std::mt19937 generator(device());
	std::uniform_int_distribution<std::size_t> distribution(0, cells.size() - 1);

	return cells[distribution(generator)];
}
