#ifndef OxoOxoWindowH
#define OxoOxoWindowH

#include "Game/GameSession.h"
#include <memory>

// The raylib front end. It only draws the session and forwards clicks to it.
class OxoWindow final
{
public:
	explicit OxoWindow(std::shared_ptr<GameSession> session);

	OxoWindow(const OxoWindow&) = delete;
	OxoWindow& operator=(const OxoWindow&) = delete;
	OxoWindow(OxoWindow&&) = delete;
	OxoWindow& operator=(OxoWindow&&) = delete;
	~OxoWindow();

	// Runs until the window is closed. Must be called on the thread that initialized MainThreadQueue.
	void run();

private:
	void update();
	void draw() const;
	void handleClick(float x, float y);
	std::string statusText() const;

	std::shared_ptr<GameSession> session;
};

#endif
