#pragma once
#include "TO4Sim.h"

// A player who understands nothing: he first does random things and then follows only what the interface shows him,
// with the speed and the inaccuracy of a hand. Uses nothing but the state that is drawn: the Guide.
class LostPlayer
{
public:
	explicit LostPlayer(uint32_t seed) : x(seed * 2654435761u + 77777u), react(0), held(0), turnX(0), turnY(0), left(0), click(0), noise(0) {}
	to4::InputFrame Wander(const to4::Sim& sim);
	to4::InputFrame Follow(const to4::Sim& sim, const to4::Guide& g);
	double Rnd() { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return (x >> 8) * (1.0 / 16777216.0); }

private:
	uint32_t x;
	int react;              // ticks until a changed picture is noticed
	uint32_t held;
	double turnX, turnY;
	int left, click;
	double noise;
	to4::Guide seen;
};
