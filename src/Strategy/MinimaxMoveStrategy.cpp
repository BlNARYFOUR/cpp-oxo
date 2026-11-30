#include "Strategy/MinimaxMoveStrategy.h"
#include <algorithm>
#include <limits>
#include <random>
#include <stdexcept>

namespace {
	constexpr int WIN_SCORE = 10;
}

std::string MinimaxMoveStrategy::name() const
{
	return "Hard";
}

// Score from the point of view of the player about to move: positive is winning.
int MinimaxMoveStrategy::negamax(const Board& board, const Mark toMove, const int depth)
{
	if (board.winningLine()) {
		// The previous player completed the line, so the player to move has lost.
		return depth - WIN_SCORE;
	}

	const std::vector<int> cells = board.emptyCells();

	if (cells.empty()) {
		return 0;
	}

	int best = std::numeric_limits<int>::min();

	for (const int cell : cells) {
		Board next = board;
		next.place(cell, toMove);
		best = std::max(best, -negamax(next, opponentOf(toMove), depth + 1));
	}

	return best;
}

int MinimaxMoveStrategy::chooseMove(const Board& board, const Mark player) const
{
	const std::vector<int> cells = board.emptyCells();

	if (cells.empty()) {
		throw std::invalid_argument("The board has no empty cell.");
	}

	int bestScore = std::numeric_limits<int>::min();
	std::vector<int> bestCells;

	for (const int cell : cells) {
		Board next = board;
		next.place(cell, player);

		const int score = -negamax(next, opponentOf(player), 1);

		if (bestScore < score) {
			bestScore = score;
			bestCells.clear();
		}

		if (bestScore == score) {
			bestCells.push_back(cell);
		}
	}

	std::random_device device;
	std::mt19937 generator(device());
	std::uniform_int_distribution<std::size_t> distribution(0, bestCells.size() - 1);

	return bestCells[distribution(generator)];
}
