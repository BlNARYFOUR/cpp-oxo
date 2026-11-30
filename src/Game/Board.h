#ifndef OxoBoardH
#define OxoBoardH

#include "Game/GameStatus.h"
#include "Game/Mark.h"
#include <array>
#include <optional>
#include <vector>

// A 3x3 board. Cells are numbered 0-8, row by row. Copies are independent, so a
// copy can be handed to a worker thread.
class Board final
{
public:
	static constexpr int SIZE = 3;
	static constexpr int CELL_COUNT = SIZE * SIZE;

	using Line = std::array<int, SIZE>;

	// Returns Mark::empty for an invalid cell.
	Mark at(int cell) const;

	// Fails (returns false) for an invalid cell, an occupied cell, or Mark::empty.
	bool place(int cell, Mark mark);

	bool isFull() const;
	std::vector<int> emptyCells() const;
	std::optional<Line> winningLine() const;
	GameStatus status() const;

private:
	static bool isValidCell(int cell);

	std::array<Mark, CELL_COUNT> cells{};
};

#endif
