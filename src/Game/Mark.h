#ifndef OxoMarkH
#define OxoMarkH

enum class Mark : int
{
	empty = 0,
	x = 1,
	o = 2,
};

constexpr Mark opponentOf(const Mark mark)
{
	if (Mark::x == mark) {
		return Mark::o;
	}

	if (Mark::o == mark) {
		return Mark::x;
	}

	return Mark::empty;
}

#endif
