#include "DI/CompositionRoot.h"
#include "Game/Board.h"
#include "Game/GameSession.h"
#include "Strategy/MinimaxMoveStrategy.h"
#include "Strategy/RandomMoveStrategy.h"
#include "Threading/MainThreadQueue.h"
#include "Util/ConsoleLogger.h"
#include <chrono>
#include <cstdlib>
#include <exception>
#include <functional>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {
	using std::chrono::milliseconds;

	void require(const bool condition, const std::string& message)
	{
		if (!condition) {
			throw std::runtime_error(message);
		}
	}

	class SilentLogger final : public ILogger
	{
	public:
		void log(const std::string&) const override
		{
		}
	};

	class FirstEmptyStrategy final : public IMoveStrategy
	{
	public:
		std::string name() const override
		{
			return "First";
		}

		int chooseMove(const Board& board, const Mark) const override
		{
			return board.emptyCells().front();
		}
	};

	class ThrowingStrategy final : public IMoveStrategy
	{
	public:
		std::string name() const override
		{
			return "Throwing";
		}

		int chooseMove(const Board&, const Mark) const override
		{
			throw std::runtime_error("strategy failure");
		}
	};

	class CellZeroStrategy final : public IMoveStrategy
	{
	public:
		std::string name() const override
		{
			return "CellZero";
		}

		int chooseMove(const Board&, const Mark) const override
		{
			return 0;
		}
	};

	std::unique_ptr<GameSession> makeSession(
		std::vector<std::shared_ptr<IMoveStrategy>> strategies,
		const milliseconds thinkTime = milliseconds(0))
	{
		GameSettings settings;
		settings.computerThinkTime = thinkTime;

		return std::make_unique<GameSession>(std::make_shared<SilentLogger>(), std::move(strategies), settings);
	}

	// Plays the main-thread queue for the given time, as a window's frame loop would.
	void pumpFor(const milliseconds duration)
	{
		const auto end = std::chrono::steady_clock::now() + duration;

		while (std::chrono::steady_clock::now() < end) {
			MainThreadQueue::waitForPending(milliseconds(5));
			MainThreadQueue::processPending();
		}
	}

	void pumpWhileThinking(const GameSession& session)
	{
		const auto limit = std::chrono::steady_clock::now() + milliseconds(5000);

		while (session.isThinking()) {
			require(std::chrono::steady_clock::now() < limit, "Timed out waiting for the computer.");
			MainThreadQueue::waitForPending(milliseconds(5));
			MainThreadQueue::processPending();
		}
	}

	void testBoardRules()
	{
		Board board;
		require(GameStatus::inProgress == board.status(), "An empty board is in progress.");
		require(board.place(4, Mark::x), "Placing on an empty cell must succeed.");
		require(!board.place(4, Mark::o), "An occupied cell must be rejected.");
		require(!board.place(-1, Mark::o) && !board.place(9, Mark::o), "Invalid cells must be rejected.");
		require(!board.place(0, Mark::empty), "Placing an empty mark must be rejected.");
		require(8 == board.emptyCells().size(), "Eight cells must remain empty.");

		Board rowWin;
		rowWin.place(0, Mark::x);
		rowWin.place(1, Mark::x);
		rowWin.place(2, Mark::x);
		require(GameStatus::xWon == rowWin.status(), "A completed row must win.");
		require(rowWin.winningLine().has_value(), "The winning line must be reported.");

		Board diagonalWin;
		diagonalWin.place(2, Mark::o);
		diagonalWin.place(4, Mark::o);
		diagonalWin.place(6, Mark::o);
		require(GameStatus::oWon == diagonalWin.status(), "A completed diagonal must win.");

		// X O X / X O O / O X X has no line.
		Board draw;
		const Mark layout[9] = {Mark::x, Mark::o, Mark::x, Mark::x, Mark::o, Mark::o, Mark::o, Mark::x, Mark::x};

		for (int cell = 0; cell < 9; ++cell) {
			draw.place(cell, layout[cell]);
		}

		require(GameStatus::draw == draw.status(), "A full board without a line is a draw.");
	}

	void testRandomStrategy()
	{
		RandomMoveStrategy strategy;
		Board board;
		board.place(0, Mark::x);
		board.place(1, Mark::o);

		for (int i = 0; i < 50; ++i) {
			const int cell = strategy.chooseMove(board, Mark::x);
			require(Mark::empty == board.at(cell), "The random strategy must choose an empty cell.");
		}

		Board full;

		for (int cell = 0; cell < 9; ++cell) {
			full.place(cell, Mark::x);
		}

		bool threw = false;

		try {
			strategy.chooseMove(full, Mark::o);
		} catch (const std::invalid_argument&) {
			threw = true;
		}

		require(threw, "A full board must be rejected.");
	}

	void testMinimaxWinsAndBlocks()
	{
		MinimaxMoveStrategy strategy;

		Board winning;
		winning.place(0, Mark::o);
		winning.place(1, Mark::o);
		winning.place(3, Mark::x);
		winning.place(4, Mark::x);
		require(2 == strategy.chooseMove(winning, Mark::o), "The strategy must take an immediate win.");

		Board blocking;
		blocking.place(0, Mark::x);
		blocking.place(1, Mark::x);
		blocking.place(4, Mark::o);
		require(2 == strategy.chooseMove(blocking, Mark::o), "The strategy must block an immediate loss.");
	}

	// X tries every possible move at every turn; O answers with minimax. X must never win.
	void exploreAgainstMinimax(const Board& board, const MinimaxMoveStrategy& strategy, int& games)
	{
		for (const int cell : board.emptyCells()) {
			Board afterHuman = board;
			afterHuman.place(cell, Mark::x);

			const GameStatus humanStatus = afterHuman.status();
			require(GameStatus::xWon != humanStatus, "The minimax strategy lost a game.");

			if (GameStatus::inProgress != humanStatus) {
				++games;

				continue;
			}

			Board afterComputer = afterHuman;
			afterComputer.place(strategy.chooseMove(afterHuman, Mark::o), Mark::o);

			if (GameStatus::inProgress != afterComputer.status()) {
				++games;

				continue;
			}

			exploreAgainstMinimax(afterComputer, strategy, games);
		}
	}

	void testMinimaxNeverLoses()
	{
		const MinimaxMoveStrategy strategy;
		int games = 0;
		exploreAgainstMinimax(Board(), strategy, games);
		require(0 < games, "No games were explored.");
	}

	void testComputerReplies()
	{
		const auto session = makeSession({std::make_shared<FirstEmptyStrategy>()});

		require(session->isHumanTurn(), "A new game starts with the human.");
		require(session->playHumanMove(4), "The human move must be accepted.");
		require(session->isThinking() && !session->isHumanTurn(), "The computer must be thinking.");
		require(!session->playHumanMove(5), "Moves while the computer thinks must be rejected.");

		pumpWhileThinking(*session);

		require(Mark::o == session->board().at(0), "The computer move must be applied.");
		require(session->isHumanTurn(), "The turn must return to the human.");
		require(!session->playHumanMove(4), "An occupied cell must be rejected.");
	}

	void testGameEnds()
	{
		const auto session = makeSession({std::make_shared<FirstEmptyStrategy>()});

		// The computer takes the first empty cell (0, then 1); the human completes row 3-4-5.
		session->playHumanMove(4);
		pumpWhileThinking(*session);
		session->playHumanMove(5);
		pumpWhileThinking(*session);
		session->playHumanMove(3);

		require(GameStatus::xWon == session->status(), "The human must win with a completed row.");
		require(!session->isThinking(), "The computer must not move after the game is over.");
		require(!session->isHumanTurn(), "No move is allowed after the game is over.");
	}

	void testRestartIgnoresStaleMove()
	{
		const auto session = makeSession({std::make_shared<FirstEmptyStrategy>()}, milliseconds(150));

		session->playHumanMove(4);
		session->restart();
		require(!session->isThinking(), "A restart must cancel the thinking state.");

		pumpFor(milliseconds(400));

		require(8 < session->board().emptyCells().size(), "A stale computer move must be ignored.");
		require(session->isHumanTurn(), "The new game must wait for the human.");
	}

	void testFailingStrategy()
	{
		const auto session = makeSession({std::make_shared<ThrowingStrategy>()});

		session->playHumanMove(4);
		pumpWhileThinking(*session);

		require(std::string::npos != session->errorMessage().find("strategy failure"), "The error must be reported.");
		require(!session->isHumanTurn(), "The game must wait for a restart after a failure.");

		session->restart();
		require(session->errorMessage().empty() && session->isHumanTurn(), "A restart must clear the failure.");
	}

	void testInvalidComputerMove()
	{
		const auto session = makeSession({std::make_shared<CellZeroStrategy>()});

		session->playHumanMove(0);
		pumpWhileThinking(*session);

		require(!session->errorMessage().empty(), "An unavailable cell must be reported as an error.");
	}

	void testSessionDestroyedWhileThinking()
	{
		{
			const auto session = makeSession({std::make_shared<FirstEmptyStrategy>()}, milliseconds(50));
			session->playHumanMove(4);
		}

		// The delivery callback runs after the session is gone and must do nothing.
		pumpFor(milliseconds(250));
	}

	void testDifficultyCycles()
	{
		const auto session = makeSession({std::make_shared<FirstEmptyStrategy>(), std::make_shared<CellZeroStrategy>()});

		require("First" == session->difficultyName(), "The first strategy is the initial difficulty.");
		session->nextDifficulty();
		require("CellZero" == session->difficultyName(), "The difficulty must advance.");
		session->nextDifficulty();
		require("First" == session->difficultyName(), "The difficulty must wrap around.");
	}

	void testInvalidSessionArguments()
	{
		bool threw = false;

		try {
			makeSession({});
		} catch (const std::invalid_argument&) {
			threw = true;
		}

		require(threw, "A session without strategies must be rejected.");
	}

	void testCompositionRoot()
	{
		const auto session = appInjector().resolve<GameSession>();

		require(session == appInjector().resolve<GameSession>(), "The session is a singleton.");
		require("Easy" == session->difficultyName(), "Easy is registered first.");
		session->nextDifficulty();
		require("Hard" == session->difficultyName(), "Hard is registered second.");
	}

	struct TestCase
	{
		const char* name;
		std::function<void()> run;
	};
}

int main()
{
	MainThreadQueue::initialize();

	const std::vector<TestCase> tests = {
		{"board rules", testBoardRules},
		{"random strategy", testRandomStrategy},
		{"minimax wins and blocks", testMinimaxWinsAndBlocks},
		{"minimax never loses", testMinimaxNeverLoses},
		{"computer replies asynchronously", testComputerReplies},
		{"game ends", testGameEnds},
		{"restart ignores stale move", testRestartIgnoresStaleMove},
		{"failing strategy", testFailingStrategy},
		{"invalid computer move", testInvalidComputerMove},
		{"session destroyed while thinking", testSessionDestroyedWhileThinking},
		{"difficulty cycles", testDifficultyCycles},
		{"invalid session arguments", testInvalidSessionArguments},
		{"composition root", testCompositionRoot},
	};

	int failures = 0;

	for (const TestCase& test : tests) {
		try {
			test.run();
			std::cout << "[pass] " << test.name << '\n';
		} catch (const std::exception& e) {
			++failures;
			std::cout << "[FAIL] " << test.name << ": " << e.what() << '\n';
		}
	}

	return 0 == failures ? EXIT_SUCCESS : EXIT_FAILURE;
}
