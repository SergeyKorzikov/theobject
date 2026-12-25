// Fixed step simulation of The Object. 60 Hz, double precision, no engine dependencies.
// Rules follow REVISION_05 (controls, frames, finite sockets) over REVISION_04 (body, states).
#pragma once

#include "TO4World.h"

#ifndef TOSIM_API
#define TOSIM_API
#endif

namespace to4
{

static const double kTick = 1.0 / 60.0;

// Logical actions. Every pair is [positive, negative].
enum EAction
{
	ActMoveFPos = 0, ActMoveFNeg,
	ActMoveRPos, ActMoveRNeg,
	ActMoveNPos, ActMoveNNeg,
	ActMoveUPos, ActMoveUNeg,
	ActRotFnPos, ActRotFnNeg,
	ActRotRnPos, ActRotRnNeg,
	ActRotUnPos, ActRotUnNeg,
	ActRotRuPos, ActRotRuNeg,
	ActObjZWPos, ActObjZWNeg,
	ActObjXWPos, ActObjXWNeg,
	ActObjYWPos, ActObjYWNeg,
	ActObjXYPos, ActObjXYNeg,
	ActSlow, ActFine,
	ActInteract, ActCancel,
	ActReset,
	ActStraighten,   // held: the section returns to the ordinary directions, a key to its first pose
	ActHint,         // help of the interface, the simulation ignores it
	ActCount
};

TOSIM_API const char* ActionName(int a);

struct InputFrame
{
	double mouseX, mouseY;   // pixels accumulated since the previous tick, +x right, +y up
	uint32_t held;
	uint32_t pressed;        // edges
	InputFrame() : mouseX(0), mouseY(0), held(0), pressed(0) {}
	bool Held(int a) const { return (held >> a & 1u) != 0; }
	bool Pressed(int a) const { return (pressed >> a & 1u) != 0; }
	double Axis(int pos) const { return (Held(pos) ? 1.0 : 0.0) - (Held(pos + 1) ? 1.0 : 0.0); }
};

enum EAbility
{
	AbMoveN = 1, AbRotateFn = 2, AbRotateRn = 4, AbObject = 8, AbMoveU = 16, AbRotateUn = 32, AbRotateRu = 64, AbPitchBasis = 128, AbObjectYW = 256
};

struct SimSettings
{
	double mouseSensitivity;  // degrees per pixel
	double objectMouse;       // degrees per pixel in object mode
	bool invertY;
	double rotationDegS;      // 20..90
	double objectDegS;
	double fineDegS;
	double comfortDegS;
	bool comfort;
	bool snap;                // 15 degree steps
	double snapDeg;
	SimSettings() : mouseSensitivity(0.12), objectMouse(0.12), invertY(false), rotationDegS(55), objectDegS(45), fineDegS(20), comfortDegS(25), comfort(false), snap(false), snapDeg(15) {}
};

enum EMode { ModeNavigation = 0, ModeFrame, ModeCompass, ModeObject, ModeInsert, ModeApproach };

enum EEvent
{
	EvFootstep = 0,   // value: surface kind
	EvLanding,        // value: impact speed
	EvContact,        // value: hidden share of the blocking normal
	EvShiftStart, EvShiftStop,
	EvRotateStart, EvRotateStop,
	EvGrab, EvRelease,
	EvFrameAligned, EvFrameRejected,
	EvCompassAccept, EvCompassReject,
	EvFitRejected, EvSocketAccept,
	EvGateCommit, EvGateOpened,
	EvCheckpoint, EvReset,
	EvDiscover,       // id: group
	EvLevelExit
};

struct SimEvent
{
	int type;
	int id;
	double value;
	Vec4 pos;
	SimEvent(int t, int i, double v, const Vec4& p) : type(t), id(i), value(v), pos(p) {}
};

struct KeyState
{
	Mat4 o;
	double slide;      // 0 pedestal, 1 socket
	bool inserted;
	KeyState() : slide(0), inserted(false) {}
};

struct SimState
{
	uint64_t tick;
	int mode;
	int station;                    // index inside the frame/compass/key list
	Vec4 p;
	Mat4 b;
	double pitch;                   // visual pitch in gravity chapters, radians
	Vec4 vel;                       // world, horizontal in gravity chapters
	double vy;
	bool grounded;
	double eyeLift;                 // presentation only: smooths stairs along u
	double stride;
	double cooldown;
	double resetHold;
	double insertTime;
	double hold;                    // seconds inside the tolerance of a station
	int stationKind;                // ModeApproach: the mode that begins at the end of the path
	std::vector<Vec4> path;         // ModeApproach: places still ahead
	bool finished;
	std::vector<KeyState> keys;
	std::vector<uint8_t> gateBits;
	std::vector<double> gateOpen;   // 0 closed .. 1 open
	std::vector<uint8_t> frameDone;
	std::vector<int> compassProgress;
	std::vector<uint8_t> discovered;
	int checkpoint;
	Vec4 checkpointP;
	Mat4 checkpointB;
	SimState() : tick(0), mode(ModeNavigation), station(-1), pitch(0), vy(0), grounded(false), eyeLift(0), stride(0), cooldown(0), resetHold(0), insertTime(0), hold(0), stationKind(0), finished(false), checkpoint(-1) {}
};

// Result of the geometric interaction query.
enum EAim { AimNone = 0, AimFrame, AimCompass, AimKey };
struct AimInfo
{
	int kind;
	int index;
	double dist;
	bool docked;       // the body stands on the place of the station
	bool usable;       // docked, or a free way leads to that place
	AimInfo() : kind(AimNone), index(-1), dist(0), docked(false), usable(false) {}
};

struct SweepHit
{
	double t;          // reached fraction
	bool hit;
	Vec4 n;            // points into the obstacle
	int cell;          // free cell that ended, or -1
	int solid;         // blocking solid, or -1
	int sphere;
	int plane;
	SweepHit() : t(1), hit(false), cell(-1), solid(-1), sphere(-1), plane(-1) {}
};

// Union of eroded free cells minus dilated solids for one body shape.
class TOSIM_API CollisionWorld
{
public:
	void Build(const World& w, const BodyShape& body);
	// Longest feasible prefix of p -> p + d. Never tunnels: intervals are exact for the eroded cells.
	void Sweep(const Vec4& p, const Vec4& d, const std::vector<Vec4>& gateOffset, SweepHit& h) const;
	bool Inside(const Vec4& p, const std::vector<Vec4>& gateOffset, double eps = 1e-6) const;
	// Moves a body that lies inside of a wall to the free place beside it; false when there is none within reach.
	bool Free(Vec4& p, const std::vector<Vec4>& gateOffset, double reach) const;
	// Geometric line query against the unmodified world; returns the distance to the first surface.
	double Ray(const World& w, const Vec4& o, const Vec4& dir, double maxDist, const std::vector<Vec4>& gateOffset, int& solid, int& cell, int& sphere) const;

	struct Body
	{
		std::vector<Plane4> planes;
		Aabb4 box;
		int source;
		int gate;
	};
	std::vector<Body> cells, solids;
	struct Ball { Vec4 c; double r; int source; };
	std::vector<Ball> balls;
	BodyShape shape;
};

struct FitReport
{
	bool fits;
	bool pathClear;
	double support[4];
	double limit[4];
	bool bad[4];
	FitReport() : fits(false), pathClear(false) { for (int i = 0; i < 4; ++i) { support[i] = limit[i] = 0; bad[i] = false; } }
};

class TOSIM_API Sim
{
public:
	Sim();
	// world must outlive the simulation.
	void Enter(const World* world, uint32_t abilities, const Mat4* basis = nullptr);
	void Step(const InputFrame& in);

	const World* world;
	SimState s;
	SimSettings settings;
	uint32_t abilities;
	std::vector<SimEvent> events;      // produced by the last step
	AimInfo aim;
	Vec4 lastMove;                     // actual displacement of the last tick
	Vec4 lastWish;                     // requested displacement of the last tick
	double activeTurn[6];              // degrees applied this tick: yaw, pitch, fn, rn, un, ru
	double activeObj[6];               // XZ YZ ZW XW YW XY

	bool Free4() const { return world && world->m.free4; }
	BodyShape Shape() const { return body; }
	Vec4 Eye() const;                  // canonical eye, without presentation smoothing
	Vec4 ViewDir() const;
	std::vector<Vec4> GateOffsets() const;
	const CollisionWorld& Collision() const { return col; }

	// Geometry of stations.
	double FrameResidual(int frame) const;    // max |n.(e-p)| / tolerance
	bool FrameAligned(int frame) const;
	double CompassError(int compass) const;   // radians to the active target
	FitReport KeyFit(int key) const;
	FitReport KeyFit(int key, const Mat4& pose) const;
	bool KeyReady(int key) const;             // fits and the way into the socket is free
	Vec4 KeyCenter(int key) const;
	Convex4 KeyBody(int key) const;
	bool KeyPoseFree(int key, const Mat4& o, const Vec4& c) const;
	const std::vector<Mat4>& KeyPoses(int key) const;   // all poses that go into the socket

	// Walks with the real rules of the body (slopes, stairs, walls) but without inertia. The end of the way is returned;
	// arrived: the body stands there; fell: it had to drop deeper than a step and lies at the returned place.
	Vec4 Walk(const Vec4& from, const Vec4& to, const std::vector<Vec4>& gates, bool& arrived, bool& fell, double step = 0.08) const;
	bool Docked(const Vec4& dock, double radius) const;
	bool AimAt(const std::string& station, int key, Vec4& dir) const;
	// Puts a place onto the floor under it.
	bool Ground(Vec4& p, const std::vector<Vec4>& gates, double depth = 4.0) const;
	// Free way of the body from its place to the place of a station; false when there is none within a few steps.
	bool PlanApproach(const Vec4& dock, const std::string& station, std::vector<Vec4>& path) const;

	void RestoreCheckpoint();
	// Makes the current resting place the safe point (after a solved station). Refused near a moving barrier.
	bool CommitHere();
	void CommitGate(int gate, bool instant);
	uint64_t Hash() const;
	int GroupAt(const Vec4& p) const;
	// Surface kind under the body.
	int SurfaceUnder() const { return surface; }

private:
	void Turn(const InputFrame& in, bool navigation);
	void MoveGravity(const InputFrame& in);
	void MoveFree(const InputFrame& in);
	void Straighten(const InputFrame& in);
	void StepApproach();
	Vec4 Stride(const Vec4& from, const Vec4& d, const std::vector<Vec4>& go, bool grounded, bool& blocked, Vec4& normal, int& mat) const;
	Vec4 PassEdge(const Vec4& from, const Vec4& dir, const std::vector<Vec4>& go) const;
	void StepObject(const InputFrame& in);
	void StepInsert();
	void Interact(const InputFrame& in);
	void UpdateAim();
	void UpdateProgress();
	Vec4 Slide(const Vec4& from, const Vec4& d, const std::vector<Vec4>& go, bool& blocked, Vec4& normal, bool flat) const;
	bool Drop(Vec4& p, double dist, const std::vector<Vec4>& go, int* mat) const;
	double Rate(double normal, const InputFrame& in) const;
	double SnapStep(int slot, double axis, double rate);

	CollisionWorld col;
	BodyShape body;
	struct Persist
	{
		std::vector<KeyState> keys;
		std::vector<uint8_t> gateBits, frameDone, discovered;
		std::vector<int> compassProgress;
	} saved;
	int surface;
	std::vector<Vec4> aimPath;         // way to the aimed station, refreshed a few times per second
	int aimPathFor;
	uint64_t aimPathTick;
	mutable int posesFor;
	mutable std::vector<Mat4> poses;
	bool shifting, rotating;
	double shiftQuiet, rotateQuiet;
	double snapLeft[12];
	double contactQuiet;
	double exitSide;
	friend class SaveCodec;
};

// ---------------------------------------------------------------------------
// What is left to do, expressed in the controls of the player. Used by the friction near a goal and by the interface.
struct TurnTask
{
	double fn, rn, un, ru;      // degrees still to turn by the pairs of keys, positive: the positive key
	bool usesRn;                // the pair r,n belongs to the solution (otherwise the view is turned first)
	Vec4 dir;                   // where the view should point, unit vector inside the present section
	double miss;                // degrees between the view and dir
	double tilt;                // degrees between the hidden directions of the section and of the goal
	bool aimFirst;              // the keys help only after the view points to dir
	TurnTask() : fn(0), rn(0), un(0), ru(0), usesRn(false), miss(0), tilt(0), aimFirst(false) {}
};
TOSIM_API void FrameTask(const Sim& sim, int frame, TurnTask& t);
TOSIM_API void CompassTask(const Sim& sim, int compass, TurnTask& t);

struct GuideCue
{
	int action;                 // positive action of the pair, the opposite one follows it
	double amount;              // what is left: degrees, or metres for the movements; the sign chooses the key
	double range;               // full deflection of the scale
	bool on;                    // this key is asked for now
	GuideCue() : action(0), amount(0), range(1), on(false) {}
};
struct Guide
{
	enum EKind { None = 0, Frame, Compass, Key, Walk };
	int kind;
	double closeness;           // 0 far .. 1 done
	bool look, lookOn;          // a direction for the view; lookOn: the view does not point there yet
	Vec4 dir;
	bool go;                    // a place to walk to
	bool walk;                  // the view points there: the key for walking is asked for
	Vec4 point;
	std::vector<Vec4> path;     // the places behind it
	GuideCue cue[6];
	int cues;
	int mouse;                  // object: 1 the mouse moves sideways, 2 up and down
	double mouseAmount;
	bool click;                 // the interaction button is asked for
	Guide() : kind(None), closeness(0), look(false), lookOn(false), go(false), walk(false), cues(0), mouse(0), mouseAmount(0), click(false) {}
	void Add(int action, double amount, double range, bool on) { if (cues < 6) { cue[cues].action = action; cue[cues].amount = amount; cue[cues].range = range; cue[cues].on = on; ++cues; } }
};

// Finds the next useful action from any state: at a station from the geometry of its goal, elsewhere along the graph of
// walkable places that is compiled for every chapter.
class TOSIM_API Mentor
{
public:
	Mentor() : world(nullptr), target(-1), gates(0), cursor(-1), clock(0), tryClock(0), ready(false), fromStart(false), stall(0), bestGo(1e300) {}
	void Reset(const World* w);
	void Update(const Sim& sim, Guide& g);
	// Walking distance to the present objective, -1 when no way is known.
	double Distance(const Sim& sim);

private:
	void Station(const Sim& sim, Guide& g);
	void Key(const Sim& sim, Guide& g);
	void Way(const Sim& sim, Guide& g);
	int Objective(const Sim& sim, Vec4& place) const;
	void Plan(const Sim& sim, const Vec4& place, uint64_t gateKey);
	int Nearest(const Sim& sim) const;
	const World* world;
	int target;
	uint64_t gates;
	std::vector<double> dist;
	std::vector<int> next;
	std::vector<float> avoid;    // places that turned out to be hard to pass
	int cursor;
	int clock, tryClock;
	bool ready;                  // the station can be taken from here
	bool fromStart;              // the key has to return to its first pose
	Vec4 console;                // direction of its console
	int stall;                   // ticks without coming nearer
	double bestGo;
	Vec4 place, aimPoint;
};

TOSIM_API uint32_t AbilityMask(const std::vector<std::string>& names);

// ---------------------------------------------------------------------------
// Save schema 3.
struct SaveData
{
	int schema;
	std::string build;
	std::string level;
	std::string manifestHash;
	std::string convention;            // feet | sphere_center
	int checkpoint;
	Vec4 p;
	Mat4 b;
	std::vector<KeyState> keys;
	std::vector<uint8_t> gateBits, frameDone, discovered;
	std::vector<int> compassProgress;
	std::vector<std::string> gateIds, frameIds, compassIds, keyIds;
	int gateTransaction;
	std::vector<std::string> completed;
	bool finale;                       // campaign completed at least once
	bool epiloguePending;              // the threshold was crossed, the exterior not finished
	SaveData() : schema(3), checkpoint(-1), gateTransaction(0), finale(false), epiloguePending(false) {}
};

class TOSIM_API SaveCodec
{
public:
	static void Capture(const Sim& sim, SaveData& d);
	// Validates every field against the world; returns false and leaves the simulation untouched on any mismatch.
	static bool Apply(const SaveData& d, Sim& sim, std::string& why);
	static std::string Encode(const SaveData& d);
	static bool Decode(const std::string& text, SaveData& d, std::string& why);
};

// ---------------------------------------------------------------------------
// Plays the authored route with ordinary key and mouse input. Used by replays and automated tests only.
class TOSIM_API Autopilot
{
public:
	explicit Autopilot(const World& w) : world(w), index(0), timer(0), stuck(0), single(0), done(false), failed(false), phase(0) {}
	InputFrame Next(const Sim& sim);
	bool Done() const { return done; }
	bool Failed() const { return failed; }
	const std::string& Reason() const { return reason; }
	size_t StepIndex() const { return index; }

private:
	bool AlignBasis(const Sim& sim, const Mat4& target, InputFrame& in, bool needUp, double tolDeg) const;
	void AimAt(const Sim& sim, const Vec4& point, InputFrame& in, double& err) const;
	const World& world;
	size_t index;
	double timer;
	double stuck, single;
	bool done, failed;
	int phase;
	Vec4 lastP;
	std::string reason;
};

} // namespace to4
