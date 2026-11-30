#ifndef OxoConsoleLoggerH
#define OxoConsoleLoggerH

#include "Util/ILogger.h"
#include <iostream>

class ConsoleLogger final : public ILogger
{
public:
	void log(const std::string& message) const override
	{
		std::cout << "[oxo] " << message << '\n';
	}
};

#endif
