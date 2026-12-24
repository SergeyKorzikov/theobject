// Private state of the application object.
#pragma once

#include "TO4View.h"

namespace to4
{

enum EPending { PendNone = 0, PendNew, PendContinue, PendNext, PendRestart, PendTitle, PendEpilogue, PendEnd, PendJump };
enum EConfirm { AskNone = 0, AskNew, AskRestart, AskTitle, AskSaveFailed, AskLoadNotice, AskDataFailed };

enum EItem
{
	ItContinue = 1, ItNew, ItSettings, ItQuit, ItResume, ItRestart, ItTitle,
	ItTabControls, ItTabDisplay, ItTabAudio, ItTabAccess, ItTabLanguage,
	ItBack, ItApply, ItDefaults, ItYes, ItNo,
	ItMouse = 40, ItObjMouse, ItInvert, ItRotSpeed, ItObjSpeed, ItRotMode, ItBindings,
	ItResolution, ItWindow, ItVsync, ItFps, ItQuality, ItScale, ItBrightness, ItFov,
	ItMaster, ItEnvironment, ItFeedback, ItFootsteps, ItInterface, ItMusic, ItMuteFocus,
	ItComfort, ItContrast, ItReduce, ItGlyphs, ItHints, ItFlash, ItTrail, ItHudScale,
	ItEnglish, ItRussian,
	ItBindFirst = 200   // + action * 2 + slot
};

enum EPair { PairYaw = 0, PairPitch, PairFn, PairRn, PairUn, PairRu };

struct App::Impl
{
	// transitions
	int pending, pendingArg;
	double cover, coverTarget, coverRate;
	Color4 coverColor;
	bool waitSlice;                  // keep covered until the first section is presented
	bool outside;                    // the place behind the last threshold, also while it is paused
	bool backdrop;                   // the world is only a background of the title
	bool loadError;
	bool review;                     // development: a fixed authored view
	std::string notice;

	Snapshot vis;                    // interpolated simulation state of this frame
	bool visValid;
	Vec4 lodEye;

	// blended space mood
	bool moodValid;
	double exposure, fogDensity, bloom, vignette;
	Vec3 fog, tint;

	// map
	bool mapValid;
	double scale, scaleTarget;
	Vec4 origin, originTarget;
	int discoveredCount;
	std::vector<uint8_t> hit;        // group volume meets the presented section
	std::vector<uint8_t> level;      // group overlaps the storey of the player
	double zoom;
	Vec2 pan;
	Vec2 dragFrom;
	bool dragging;
	double pairGlow[6], pairArc[6], objGlow[6], objArc[6];
	double shiftGlow, upGlow;
	Vec4 shiftFrom;
	int shiftSign;
	bool shiftBlocked;
	std::vector<Vec4> trail;
	double trailClock;
	double contact;
	double gatePulse;
	int pulseGate;
	double reject, fitFlash;
	FitReport fit;
	double aim;
	int aimKind;
	bool aimDocked;

	// hints
	uint32_t learned;                // bit per hint kind
	double shiftSum, turnSum[4], upSum, walkSum, lookSum;
	std::string hintKeys[4];
	int hintCount;
	double hintAlpha;
	int hintKind;
	double idle;                     // seconds without progress
	double hintQuiet;
	double lmb, tabHint;

	// guidance: what is left to do at a station, and the way when it was asked for
	Mentor mentor;
	Guide guide;
	double help;                     // seconds of help that was asked for with the key
	double lead;                     // seconds of the way shown by itself after a barrier has opened
	double stay;                     // seconds at the present station
	double ring, ringGood;           // shown closeness and the flash of a reached goal
	double gauge;                    // alpha of the scales
	double wayAlpha, offer, upright; // alpha of the way, of the help key and of the levelling key
	double tilted;                   // seconds on foot with a tilted section
	double chapterTime;              // seconds of play since the chapter began
	bool strong;                     // name the keys and the direction

	// audio
	std::vector<AudioShot> queue;
	uint64_t seed;
	int lastVar[8][2];
	double cool[4];
	struct Track { std::string id; int serial; double gain, target, rate, pos, length; Track() : serial(0), gain(0), target(0), rate(0), pos(0), length(0) {} };
	Track track[2];
	std::string wantTrack;
	double musicDelay;
	double duck;
	int musicSerial;
	std::vector<double> dripNext;
	std::vector<double> loopGain;
	double envFade, uiCool;
	int reverb;

	double menuAlpha;
	double scroll;
	int hover;
	double epiCover;
	double hudFade;

	Impl() : pending(PendNone), pendingArg(0), cover(1), coverTarget(0), coverRate(1), coverColor(0, 0, 0, 1), waitSlice(true), outside(false), backdrop(false), loadError(false), review(false),
		visValid(false), moodValid(false), exposure(1), fogDensity(0), bloom(.35), vignette(.25),
		mapValid(false), scale(4), scaleTarget(4), discoveredCount(0), zoom(1), dragging(false), shiftGlow(0), upGlow(0), shiftSign(0), shiftBlocked(false), trailClock(0),
		contact(0), gatePulse(0), pulseGate(-1), reject(0), fitFlash(0), aim(0), aimKind(0), aimDocked(false),
		learned(0), shiftSum(0), upSum(0), walkSum(0), lookSum(0), hintCount(0), hintAlpha(0), hintKind(-1), idle(0), hintQuiet(0), lmb(0), tabHint(0),
		help(0), lead(0), stay(0), ring(0), ringGood(0), gauge(0), wayAlpha(0), offer(0), upright(0), tilted(0), chapterTime(0), strong(false),
		seed(0x9E3779B97F4A7C15ULL), musicDelay(0), duck(0), musicSerial(0), envFade(0), uiCool(0), reverb(0), menuAlpha(0), scroll(0), hover(-1), epiCover(0), hudFade(1)
	{
		for (int i = 0; i < 6; ++i) pairGlow[i] = pairArc[i] = objGlow[i] = objArc[i] = 0;
		for (int i = 0; i < 4; ++i) { turnSum[i] = 0; cool[i] = 0; }
		for (int i = 0; i < 8; ++i) lastVar[i][0] = lastVar[i][1] = -1;
	}

	uint32_t Random()
	{
		seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17;
		return (uint32_t)(seed >> 16);
	}
	double Random01() { return (Random() & 0xFFFFFF) / 16777216.0; }
	void Cover(double target, double seconds, const Color4& c)
	{
		coverTarget = target;
		coverRate = 1.0 / MaxT(0.02, seconds);
		if (cover <= 0.001 || target > 0.5) coverColor = c;
	}
};

enum EHint { HintWalk = 0, HintShift, HintFn, HintRn, HintObject, HintUp, HintUn, HintRu, HintInteract, HintTab,
	HintFrame, HintCompass, HintKey, HintHelp, HintFrameRn, HintFrame4, HintCompass4, HintKey4, HintLevel };

// Every new kind of station is explained completely until one of them has been solved.
inline int StationHint(const Sim& sim, int mode)
{
	const bool four = sim.Free4();
	if (mode == ModeFrame) return four ? HintFrame4 : ((sim.abilities & AbRotateRn) ? HintFrameRn : HintFrame);
	if (mode == ModeCompass) return four ? HintCompass4 : HintCompass;
	return (sim.abilities & AbObjectYW) ? HintKey4 : HintKey;
}

static const Color4 kTextMain(0.914f, 0.925f, 0.910f, 1.f);      // E9ECE8
static const Color4 kTextSecond(0.663f, 0.702f, 0.694f, 1.f);    // A9B3B1
static const Color4 kInk(0.071f, 0.106f, 0.114f, 1.f);           // 121B1D
static const Color4 kAccent(0.718f, 0.835f, 0.808f, 1.f);        // B7D5CE
static const Color4 kDisabled(0.471f, 0.506f, 0.498f, 1.f);      // 78817F
static const Color4 kPanel(0.063f, 0.098f, 0.106f, 1.f);         // 10191B

static const Color4 kGood(1.f, 0.925f, 0.74f, 1.f);                // a reached goal, the colour of the warm light

inline double Toward(double v, double target, double step) { return v < target ? MinT(target, v + step) : MaxT(target, v - step); }
inline double Ease(double v, double target, double dt, double tau) { return target + (v - target) * std::exp(-dt / MaxT(1e-4, tau)); }

} // namespace to4
