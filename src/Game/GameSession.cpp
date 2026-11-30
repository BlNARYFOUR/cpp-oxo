#include "Game/GameSession.h"
#include "Async/AsyncException.h"
#include "Async/AsyncResult.h"
#include <chrono>
#include <stdexcept>
#include <thread>
#include <utility>

GameSession::GameSession(
	std::shared_ptr<ILogger> logger,
	std::vector<std::shared_ptr<IMoveStrategy>> strategies,
	GameSettings settings)
	: logger(std::move(logger)),
	  strategies(std::move(strategies)),
	  settings(settings)
{
	if (!this->logger) {
		throw std::invalid_argument("GameSession requires a logger.");
	}

	if (this->strategies.empty()) {
		throw std::invalid_argument("GameSession requires at least one move strategy.");
	}

	for (const auto& strategy : this->strategies) {
		if (!strategy) {
			throw std::invalid_argument("GameSession cannot use a null move strategy.");
		}
	}
}

const Board& GameSession::board() const
{
	return currentBoard;
}

GameStatus GameSession::status() const
{
	return currentBoard.status();
}

bool GameSession::isHumanTurn() const
{
	return GameStatus::inProgress == status() && !thinking && error.empty();
}

bool GameSession::isThinking() const
{
	return thinking;
}

const std::string& GameSession::errorMessage() const
{
	return error;
}

bool GameSession::playHumanMove(const int cell)
{
	if (!isHumanTurn() || !currentBoard.place(cell, HUMAN)) {
		return false;
	}

	logger->log("Human plays cell " + std::to_string(cell));

	if (GameStatus::inProgress == status()) {
		startComputerMove();
	}

	return true;
}

void GameSession::restart()
{
	currentBoard = Board();
	error.clear();
	thinking = false;
	++generation;
	logger->log("New game (" + difficultyName() + ")");
}

void GameSession::nextDifficulty()
{
	difficulty = (difficulty + 1) % strategies.size();
	logger->log("Difficulty: " + difficultyName());
}

std::string GameSession::difficultyName() const
{
	return strategies[difficulty]->name();
}

void GameSession::startComputerMove()
{
	thinking = true;

	// The worker only receives copies: it never touches the session, the logger or the DI container.
	AsyncResult<int> move([snapshot = currentBoard,
						   strategy = strategies[difficulty],
						   thinkTime = settings.computerThinkTime]() {
		std::this_thread::sleep_for(thinkTime);

		return strategy->chooseMove(snapshot, COMPUTER);
	});

	const std::weak_ptr<int> alive = lifetime;
	const std::uint64_t moveGeneration = generation;

	move
		.then([this, alive, moveGeneration](const int cell) {
			if (!alive.expired()) {
				applyComputerMove(moveGeneration, cell);
			}
		})
		.onError([this, alive, moveGeneration](const AsyncException& e) {
			if (!alive.expired()) {
				failComputerMove(moveGeneration, e.what());
			}
		});
}

void GameSession::applyComputerMove(const std::uint64_t moveGeneration, const int cell)
{
	// The game was restarted while the computer was thinking.
	if (moveGeneration != generation) {
		return;
	}

	thinking = false;

	if (!currentBoard.place(cell, COMPUTER)) {
		failComputerMove(moveGeneration, "The computer chose an unavailable cell.");

		return;
	}

	logger->log("Computer plays cell " + std::to_string(cell));
}

void GameSession::failComputerMove(const std::uint64_t moveGeneration, const std::string& message)
{
	if (moveGeneration != generation) {
		return;
	}

	thinking = false;
	error = message;
	logger->log("Computer move failed: " + message);
}
