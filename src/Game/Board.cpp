#include "Game/Board.h"
#include <algorithm>

namespace {
	constexpr std::array<Board::Line, 8> LINES = {{
		{0, 1, 2},
		{3, 4, 5},
		{6, 7, 8},
		{0, 3, 6},
		{1, 4, 7},
		{2, 5, 8},
		{0, 4, 8},
		{2, 4, 6},
	}};
}

bool Board::isValidCell(const int cell)
{
	return 0 <= cell && cell < CELL_COUNT;
}

Mark Board::at(const int cell) const
{
	if (!isValidCell(cell)) {
		return Mark::empty;
	}

	return cells[static_cast<std::size_t>(cell)];
}

bool Board::place(const int cell, const Mark mark)
{
	if (!isValidCell(cell) || Mark::empty == mark || Mark::empty != at(cell)) {
		return false;
	}

	cells[static_cast<std::size_t>(cell)] = mark;

	return true;
}

bool Board::isFull() const
{
	return std::none_of(cells.begin(), cells.end(), [](const Mark mark) { return Mark::empty == mark; });
}

std::vector<int> Board::emptyCells() const
{
	std::vector<int> result;

	for (int cell = 0; cell < CELL_COUNT; ++cell) {
		if (Mark::empty == at(cell)) {
			result.push_back(cell);
		}
	}

	return result;
}

std::optional<Board::Line> Board::winningLine() const
{
	for (const Line& line : LINES) {
		const Mark first = at(line[0]);

		if (Mark::empty != first && first == at(line[1]) && first == at(line[2])) {
			return line;
		}
	}

	return std::nullopt;
}

GameStatus Board::status() const
{
	const std::optional<Line> line = winningLine();

	if (line) {
		return Mark::x == at((*line)[0]) ? GameStatus::xWon : GameStatus::oWon;
	}

	return isFull() ? GameStatus::draw : GameStatus::inProgress;
}
