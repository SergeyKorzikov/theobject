#pragma once
#include "TO4Sim.h"

struct ReplayResult
{
	bool ok;
	std::string reason;
	double seconds, length;
	int step, steps, outside, visited;
	to4::Vec4 p;
	uint64_t hash;
	ReplayResult() : ok(false), seconds(0), length(0), step(0), steps(0), outside(0), visited(0), hash(0) {}
};
ReplayResult RunReplay(const to4::World& w, bool verbose);

struct CutResult
{
	bool openReaches, fixedWReaches;
	int unreached;
	std::vector<std::string> sealed;   // rooms that look open but can not be entered
	std::vector<std::pair<std::string, bool>> gateCuts;
	std::vector<std::string> overlaps;
	CutResult() : openReaches(false), fixedWReaches(false), unreached(0) {}
};
CutResult ProveCuts(const to4::World& w);

// A curious player: random walking, shifting and turning from many points of the route.  Finds unprotected edges and traps.
struct WanderResult
{
	double minutes;
	int outside;
	struct Fall { to4::Vec4 from, to; double height; };
	std::vector<Fall> falls;
	WanderResult() : minutes(0), outside(0) {}
};
WanderResult Wander(const to4::World& w, double minutes, uint32_t seed);
