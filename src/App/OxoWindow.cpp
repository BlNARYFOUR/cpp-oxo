#include "App/OxoWindow.h"
#include "Threading/MainThreadQueue.h"
#include <raylib.h>
#include <cmath>
#include <string>
#include <utility>

namespace {
	constexpr int WINDOW_WIDTH = 480;
	constexpr int WINDOW_HEIGHT = 620;
	constexpr int TARGET_FPS = 60;

	constexpr int BOARD_X = 30;
	constexpr int BOARD_Y = 100;
	constexpr int CELL_SIZE = 140;
	constexpr int MARK_PADDING = 28;
	constexpr float MARK_THICKNESS = 12.0F;
	constexpr float WIN_LINE_THICKNESS = 8.0F;

	constexpr int TITLE_FONT_SIZE = 30;
	constexpr int BUTTON_FONT_SIZE = 22;
	constexpr int BUTTON_Y = 540;
	constexpr int BUTTON_WIDTH = 200;
	constexpr int BUTTON_HEIGHT = 50;
	constexpr Rectangle RESTART_BUTTON = {30, BUTTON_Y, BUTTON_WIDTH, BUTTON_HEIGHT};
	constexpr Rectangle DIFFICULTY_BUTTON = {250, BUTTON_Y, BUTTON_WIDTH, BUTTON_HEIGHT};

	constexpr Color BACKGROUND = {245, 245, 240, 255};
	constexpr Color GRID_COLOR = {60, 60, 70, 255};
	constexpr Color X_COLOR = {200, 60, 60, 255};
	constexpr Color O_COLOR = {50, 110, 200, 255};
	constexpr Color WIN_COLOR = {40, 160, 90, 255};
	constexpr Color BUTTON_COLOR = {225, 225, 220, 255};
	constexpr Color ERROR_COLOR = {190, 40, 40, 255};

	Vector2 cellCenter(const int cell)
	{
		const int column = cell % Board::SIZE;
		const int row = cell / Board::SIZE;

		return {static_cast<float>(BOARD_X + column * CELL_SIZE + CELL_SIZE / 2),
				static_cast<float>(BOARD_Y + row * CELL_SIZE + CELL_SIZE / 2)};
	}

	void drawMark(const Mark mark, const Vector2 center)
	{
		const float half = static_cast<float>(CELL_SIZE / 2 - MARK_PADDING);

		if (Mark::x == mark) {
			DrawLineEx({center.x - half, center.y - half}, {center.x + half, center.y + half}, MARK_THICKNESS, X_COLOR);
			DrawLineEx({center.x - half, center.y + half}, {center.x + half, center.y - half}, MARK_THICKNESS, X_COLOR);
		} else if (Mark::o == mark) {
			DrawRing(center, half - MARK_THICKNESS / 2, half + MARK_THICKNESS / 2, 0, 360, 48, O_COLOR);
		}
	}

	void drawButton(const Rectangle& bounds, const std::string& label)
	{
		DrawRectangleRec(bounds, BUTTON_COLOR);
		DrawRectangleLinesEx(bounds, 2, GRID_COLOR);

		const int textWidth = MeasureText(label.c_str(), BUTTON_FONT_SIZE);
		DrawText(label.c_str(),
				 static_cast<int>(bounds.x) + (static_cast<int>(bounds.width) - textWidth) / 2,
				 static_cast<int>(bounds.y) + (static_cast<int>(bounds.height) - BUTTON_FONT_SIZE) / 2,
				 BUTTON_FONT_SIZE,
				 GRID_COLOR);
	}
}

OxoWindow::OxoWindow(std::shared_ptr<GameSession> session)
	: session(std::move(session))
{
	InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "OXO");
	SetTargetFPS(TARGET_FPS);
}

OxoWindow::~OxoWindow()
{
	CloseWindow();
}

void OxoWindow::run()
{
	while (!WindowShouldClose()) {
		update();
		draw();
	}
}

void OxoWindow::update()
{
	// Delivers finished computer moves to the session on this (the main) thread.
	MainThreadQueue::processPending();

	if (IsKeyPressed(KEY_R)) {
		session->restart();
	}

	if (IsKeyPressed(KEY_D)) {
		session->nextDifficulty();
	}

	if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
		const Vector2 mouse = GetMousePosition();
		handleClick(mouse.x, mouse.y);
	}
}

void OxoWindow::handleClick(const float x, const float y)
{
	const Vector2 point = {x, y};

	if (CheckCollisionPointRec(point, RESTART_BUTTON)) {
		session->restart();

		return;
	}

	if (CheckCollisionPointRec(point, DIFFICULTY_BUTTON)) {
		session->nextDifficulty();

		return;
	}

	const int column = static_cast<int>(std::floor((x - BOARD_X) / CELL_SIZE));
	const int row = static_cast<int>(std::floor((y - BOARD_Y) / CELL_SIZE));

	if (column < 0 || Board::SIZE <= column || row < 0 || Board::SIZE <= row) {
		return;
	}

	session->playHumanMove(row * Board::SIZE + column);
}

std::string OxoWindow::statusText() const
{
	if (!session->errorMessage().empty()) {
		return "Computer failed - press R";
	}

	switch (session->status()) {
		case GameStatus::xWon:
			return "You win!";
		case GameStatus::oWon:
			return "Computer wins";
		case GameStatus::draw:
			return "It's a draw";
		case GameStatus::inProgress:
			break;
	}

	if (session->isThinking()) {
		const int dots = 1 + static_cast<int>(GetTime() * 3) % 3;

		return "Computer is thinking" + std::string(static_cast<std::size_t>(dots), '.');
	}

	return "Your turn (X)";
}

void OxoWindow::draw() const
{
	BeginDrawing();
	ClearBackground(BACKGROUND);

	const bool failed = !session->errorMessage().empty();
	DrawText(statusText().c_str(), BOARD_X, 36, TITLE_FONT_SIZE, failed ? ERROR_COLOR : GRID_COLOR);

	const int boardEnd = Board::SIZE * CELL_SIZE;

	for (int line = 1; line < Board::SIZE; ++line) {
		const int offset = line * CELL_SIZE;
		DrawLineEx({static_cast<float>(BOARD_X + offset), static_cast<float>(BOARD_Y)},
				   {static_cast<float>(BOARD_X + offset), static_cast<float>(BOARD_Y + boardEnd)},
				   4.0F,
				   GRID_COLOR);
		DrawLineEx({static_cast<float>(BOARD_X), static_cast<float>(BOARD_Y + offset)},
				   {static_cast<float>(BOARD_X + boardEnd), static_cast<float>(BOARD_Y + offset)},
				   4.0F,
				   GRID_COLOR);
	}

	for (int cell = 0; cell < Board::CELL_COUNT; ++cell) {
		drawMark(session->board().at(cell), cellCenter(cell));
	}

	const auto winningLine = session->board().winningLine();

	if (winningLine) {
		DrawLineEx(cellCenter((*winningLine)[0]), cellCenter((*winningLine)[2]), WIN_LINE_THICKNESS, WIN_COLOR);
	}

	drawButton(RESTART_BUTTON, "Restart (R)");
	drawButton(DIFFICULTY_BUTTON, session->difficultyName() + " (D)");

	EndDrawing();
}
