#ifndef OxoILoggerH
#define OxoILoggerH

#include <string>

class ILogger
{
public:
	ILogger() = default;
	ILogger(const ILogger&) = default;
	ILogger& operator=(const ILogger&) = default;
	ILogger(ILogger&&) = default;
	ILogger& operator=(ILogger&&) = default;
	virtual ~ILogger() = default;

	// Not assumed to be thread-safe: call it from the main thread only.
	virtual void log(const std::string& message) const = 0;
};

#endif
