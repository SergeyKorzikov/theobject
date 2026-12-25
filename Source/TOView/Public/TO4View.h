// Everything the player sees and hears that does not need an engine: presentation snapshots, HUD, map,
// menus, settings, hints, station light rails, audio direction, saves and the campaign state machine.
// The host (Unreal module or the offline tools) feeds input and draws what this module returns.
#pragma once

#include "TO4Sim.h"

#include <memory>

#ifndef TOVIEW_API
#define TOVIEW_API
#endif

namespace to4
{

// ---------------------------------------------------------------------------
// Vector drawing in logical pixels, canvas height is 1080, width follows the aspect ratio.

struct Color4
{
	float r, g, b, a;   // sRGB components
	Color4() : r(1), g(1), b(1), a(1) {}
	Color4(float ar, float ag, float ab, float aa) : r(ar), g(ag), b(ab), a(aa) {}
	Color4 Fade(double k) const { return Color4(r, g, b, (float)(a * k)); }
};

struct DrawCmd
{
	enum Kind { Rect = 0, Line, Disc, Text, Clip, Unclip };
	int kind;
	Color4 color;
	float x, y, w, h;               // Rect, Clip; Disc uses x, y, w = radius; Text uses x, y
	float width;                    // line thickness
	float size;                     // text pixel size
	float spacing;                  // letter spacing in pixels
	int align;                      // 0 left, 1 centre, 2 right
	int weight;                     // 300 or 400
	std::vector<Vec2> pts;          // Line strip
	std::string text;               // UTF-8
	DrawCmd() : kind(Rect), x(0), y(0), w(0), h(0), width(1), size(16), spacing(0), align(0), weight(400) {}
};

class TOVIEW_API DrawList
{
public:
	std::vector<DrawCmd> cmds;
	double blur;                    // 0..1 background blur request
	DrawList() : blur(0) {}
	void Reset() { cmds.clear(); blur = 0; }
	void Rect(double x, double y, double w, double h, const Color4& c);
	void Line(const Vec2& a, const Vec2& b, const Color4& c, double width);
	void Dashed(const Vec2& a, const Vec2& b, const Color4& c, double width, double dash, double gap);
	void Strip(const std::vector<Vec2>& p, const Color4& c, double width);
	void Ring(const Vec2& c, double r, const Color4& col, double width, double from = 0.0, double to = 1.0);
	void Disc(const Vec2& c, double r, const Color4& col);
	void Text(double x, double y, const std::string& s, double size, const Color4& c, int align = 0, int weight = 400, double spacing = 0);
	void Clip(double x, double y, double w, double h);
	void Unclip();
};

// ---------------------------------------------------------------------------
// Settings and key bindings

struct Resolution
{
	int w, h;
	Resolution() : w(1280), h(720) {}
	Resolution(int aw, int ah) : w(aw), h(ah) {}
};

struct DisplaySettings
{
	Resolution res;
	int window;        // 0 fullscreen, 1 borderless window, 2 window
	bool vsync;
	int fpsLimit;      // 0 = unlimited
	int quality;       // 0 low, 1 medium, 2 high
	int resScale;      // percent
	double brightness; // 0.6 .. 1.5
	double hfov;       // degrees at 16:9
	DisplaySettings() : window(1), vsync(true), fpsLimit(60), quality(1), resScale(100), brightness(1.0), hfov(90) {}
};

struct AudioSettings
{
	double master, environment, feedback, footsteps, ui, music;
	bool muteUnfocused;
	AudioSettings() : master(.75), environment(.65), feedback(.80), footsteps(.8), ui(.7), music(.8), muteUnfocused(true) {}
};

struct AccessSettings
{
	bool highContrast;
	bool reduceMotion;
	bool keyGlyphs;         // always show the physical keys of the active pair
	bool hints;
	bool contactFlash;
	bool mapTrail;
	double hudScale;        // 0.75 .. 1.5
	AccessSettings() : highContrast(false), reduceMotion(false), keyGlyphs(false), hints(true), contactFlash(true), mapTrail(false), hudScale(1.0) {}
};

// Keys are engine neutral names that coincide with the Unreal FKey names.
struct Bindings
{
	std::string key[ActCount][2];   // primary, alternative
	TOVIEW_API void Defaults();
	// Index of the action that already uses a key inside the same context, or -1.
	TOVIEW_API int Conflict(int action, const std::string& k) const;
};

struct TOVIEW_API Settings
{
	DisplaySettings display;
	AudioSettings audio;
	AccessSettings access;
	SimSettings sim;
	Bindings keys;
	std::string language;           // en, ru
	Settings();
	std::string Encode() const;
	bool Decode(const std::string& text);
};

TOVIEW_API const char* Tr(const std::string& language, const char* id);
TOVIEW_API std::string KeyLabel(const std::string& key, const std::string& language);

// ---------------------------------------------------------------------------
// Presentation

// Immutable state from which one picture, one map and one sound field are made.
struct Snapshot
{
	uint64_t tick;
	Vec4 p;
	Mat4 b;
	double pitch;
	double eyeLift;
	int mode, station;
	std::vector<double> gateOpen;
	std::vector<KeyState> keys;
	std::vector<uint8_t> discovered, frameDone, gateBits;
	std::vector<int> compassProgress;
	Snapshot() : tick(0), pitch(0), eyeLift(0), mode(0), station(-1) {}
};
TOVIEW_API Snapshot TakeSnapshot(const Sim& sim);
TOVIEW_API Snapshot Blend(const Snapshot& a, const Snapshot& b, double t, bool free4);

struct SliceJob
{
	uint64_t id;                     // 0 = none
	std::shared_ptr<const World> world;
	SliceRequest rq;
	Snapshot snap;
	SliceJob() : id(0) {}
};

struct SceneLight { Vec3 p, dir; Vec3 color; double candela, radius, inner, outer; bool spot, shadow; };
struct SceneBall { int index; Vec3 p; double r; int mat; };

struct SceneFrame
{
	bool active;                     // a section is presented
	bool epilogue;
	uint64_t slice;                  // id of the section the camera belongs to
	Vec3 eye, forward, up;           // section coordinates (m1, m2, m3) in metres, epilogue: world metres
	Mat4 m;                          // frame of the presented section
	Vec4 anchor;
	double hfov;                     // for the current aspect ratio
	double exposure;
	Vec3 fogColor;
	double fogDensity;
	Vec3 tint;
	double bloom, vignette;
	std::vector<SceneLight> lights;
	std::vector<SceneBall> balls;
	std::vector<MeshSection> loose;  // keys and light rails, rebuilt every frame
	double fade;                     // 0 clear .. 1 covered
	Color4 fadeColor;
	double time;
	SceneFrame() : active(false), epilogue(false), slice(0), hfov(90), exposure(1), fogDensity(0), tint(1, 1, 1), bloom(.35), vignette(.25), fade(1), fadeColor(0, 0, 0, 1), time(0) {}
};

// ---------------------------------------------------------------------------
// Audio description. Banks are asset names, the host only plays what it is told.

enum EBus { BusMusic = 0, BusEnvironment, BusFeedback, BusFootsteps, BusUi };

struct AudioShot
{
	std::string sound;       // asset id, variations already selected
	double gain, pitch;
	bool spatial;
	Vec3 dir;                // camera space direction r, u, f
	double lowpass;          // Hz
	AudioShot() : gain(1), pitch(1), spatial(false), lowpass(20000) {}
};
struct AudioLoop
{
	std::string sound;
	int slot;                // stable voice index
	double gain;
	bool spatial;
	Vec3 dir;
	double lowpass;
	AudioLoop() : slot(0), gain(0), spatial(false), lowpass(20000) {}
};
struct MusicVoice
{
	std::string track;       // empty = silent
	int serial;              // increases when the track has to start from the beginning
	double gain;
	MusicVoice() : serial(0), gain(0) {}
};
struct ReverbPreset { double decay, gain, highFrequency, reflections, diffusion, send; };

struct AudioFrame
{
	std::vector<AudioShot> shots;
	std::vector<AudioLoop> loops;
	MusicVoice music[2];
	int reverb;              // preset index
	bool paused;             // spatial voices are frozen
	AudioFrame() : reverb(0), paused(false) {}
};
TOVIEW_API const ReverbPreset& GetReverb(int index);

// ---------------------------------------------------------------------------
// Host services

struct Host
{
	virtual ~Host() {}
	virtual bool ReadUser(const std::string& name, std::string& out) = 0;
	virtual bool WriteUser(const std::string& name, const std::string& data) = 0; // atomic replace
	virtual void ApplyDisplay(const DisplaySettings& d) = 0;
	virtual std::vector<Resolution> Resolutions() = 0;
	virtual Resolution FirstPicture() { return Resolution(); } // size of the picture until the player chooses one
	virtual std::string FirstLanguage() { return "en"; }       // the one of the computer when the game has it
	virtual void Quit() = 0;
	virtual double TextWidth(const std::string& s, double size, int weight) = 0;
};

// Loads a chapter, safe to call from a worker thread. manifest and binary are the two files of the chapter.
TOVIEW_API std::shared_ptr<const World> LoadChapter(const std::string& manifest, const std::string& binary, std::string& err, const std::string& places = std::string());

static const int kChapters = 13;
TOVIEW_API const char* ChapterId(int i);

// ---------------------------------------------------------------------------
// Exterior of the epilogue: ordinary three dimensional walking, metres, Y up.

struct TOVIEW_API EpilogueSite
{
	struct Wall { Vec2 a, b; };                   // plan coordinates x, z; solid on both sides
	std::vector<Wall> walls;
	struct Patch { std::vector<Vec2> poly; double y; int surface; };
	std::vector<Patch> patches;                   // first match wins
	Vec3 start;
	double startYaw;                              // degrees
	Vec3 tower;                                   // point the player is expected to look at
	EpilogueSite() : startYaw(0) {}
	bool Load(const std::string& json);
	double Ground(double x, double z, int& surface) const;
};

struct EpilogueState
{
	Vec3 p;                 // feet
	double yaw, pitch;      // degrees
	Vec2 vel;
	double stride;
	double time, yawSum, lookTime;
	bool ending;
	double endTime;
	EpilogueState() : yaw(0), pitch(0), stride(0), time(0), yawSum(0), lookTime(0), ending(false), endTime(0) {}
};

// ---------------------------------------------------------------------------
// The application

enum EScreen { ScrTitle = 0, ScrPlay, ScrPause, ScrMap, ScrSettings, ScrConfirm, ScrLoading, ScrEpilogue, ScrEnd };

class TOVIEW_API App
{
public:
	explicit App(Host& h);
	~App();

	// Startup: reads settings and the save. Call once.
	void Start();

	// Input. Keys are the names used by Bindings.
	void OnKey(const std::string& key, bool down);
	void OnMouse(double dx, double dy);
	void OnPointer(double x, double y);        // logical pixels
	void OnWheel(double d);
	void OnFocus(bool focused);

	// Chapter streaming: the host loads what WantedChapter returns and hands it over.
	int WantedChapter() const;                 // -1 = nothing to load
	void GiveChapter(int index, const std::shared_ptr<const World>& w);
	void ChapterFailed(int index, const std::string& err);
	void GiveSite(const EpilogueSite& s) { site = s; }

	// One rendered frame.
	// pixelsW, pixelsH: physical size of the viewport. The logical canvas is always 1080 high.
	void Advance(double seconds, double pixelsW, double pixelsH);

	// Section streaming. NextSlice returns a job when the displayed section is out of date and none is running.
	SliceJob NextSlice();
	void SliceDone(uint64_t id);

	const SceneFrame& Scene() const { return scene; }
	const DrawList& Ui() const { return ui; }
	const AudioFrame& Audio() const { return audio; }
	bool WantsCursor() const;
	int Screen() const { return screen; }
	int Chapter() const { return chapter; }
	const Settings& Config() const { return settings; }
	const Sim& Simulation() const { return sim; }
	// What the interface tells the player at this moment.
	const Guide& ShownGuide() const;
	bool Finale() const { return save.finale; }
	// Replays drive the simulation with the same entry point as the keyboard.
	void SetAutopilot(bool on) { autopilot = on; }
	// Development and tests.
	void JumpTo(int index);
	void JumpOutside();
	void OpenScreen(int s) { screen = s; focus = 0; }
	// Shows an authored view of the current chapter; the simulation and the interface stand still. -1 leaves the mode.
	bool Review(int view);

private:
	struct Impl;
	struct Item { std::string label, value; int id; double x, y, w, h; bool enabled; double frac; Item() : id(0), x(0), y(0), w(0), h(0), enabled(true), frac(-1) {} };

	// flow
	void BeginNew();
	void BeginContinue();
	void EnterChapter(int index, bool fromSave);
	void LeaveChapter();
	void StoreCheckpoint();
	bool WriteSave();
	void BackToTitle();
	void TickSim(const InputFrame& in);
	void Activate(int id);
	void Adjust(int id, double dir);
	void Back();
	void SaveSettings();
	InputFrame Collect();
	bool KeyHeld(int action) const;
	int ActionOf(const std::string& key) const;

	// drawing
	void DrawUi();
	void DrawTitle();
	void DrawPause();
	void DrawSettings();
	void DrawConfirm();
	void DrawHud(const Snapshot& s, double alpha);
	void DrawMapPanel(const Snapshot& s, int plane, double x, double y, double w, double h, double scale, const Vec4& origin, bool big, double alpha);
	void DrawMapScreen();
	void DrawTesseract(const Vec2& c, double r, const Mat4& b, double alpha);
	void DrawKeyInset(const Snapshot& s, const Vec2& c, double r, double alpha);
	void DrawHints(double alpha);
	void DrawGuide(const Snapshot& s, double alpha);
	void DrawWay(const Snapshot& s, double alpha);
	void DrawGauge(const Vec2& c, double w, int action, double at, bool need, double alpha);
	void DrawControls(double x, double y, double alpha);
	void DrawLevelKey(const Vec2& c, double alpha, bool lit);
	double KeyWidth(const std::string& key, double size);
	void List(std::vector<Item>& items, double x, double y, double step, double size);
	void DrawKeyGlyph(double x, double y, const std::string& key, double size, double alpha, bool active);

	// scene
	void UpdateScene(double dt);
	void UpdateAudio(double dt);
	void UpdateMap(double dt, const Snapshot& s);
	void BuildLoose(const Snapshot& s);
	void UpdateHints(double dt);
	void UpdateGuide(double dt);
	// Direction in the presented section -> canvas. False behind the eye, the point then shows only the side.
	bool Project(const Vec4& v, Vec2& out) const;
	void StepEpilogue(double dt);
	const Snapshot& Shown() const { return shown; }

	Host& host;
	Settings settings, edited;
	SaveData save;
	bool haveSave;
	Sim sim;
	std::shared_ptr<const World> world, nextWorld;
	int chapter, nextIndex, wanted;
	bool enterFromSave;
	int screen, returnTo, tab, focus, lastFocus, confirm, capture, captureSlot;
	double canvasW, aspect, pixel;       // pixel: physical pixels per logical pixel
	double accumulator;
	double transition;            // seconds since the screen changed
	double clock;
	Vec2 pointer;
	bool pointerMoved, pointerDown;
	std::vector<std::string> held, pressed;
	double mouseX, mouseY;
	bool focused;
	std::vector<Item> items;      // interactive items of the current frame

	Snapshot prev, cur, shown;
	Mat4 meshFrame;
	Vec4 meshN;
	struct Section { uint64_t id; Vec4 anchor; Mat4 m; std::vector<double> gates; Snapshot snap; bool valid; Section() : id(0), valid(false) {} };
	Section presented, flying;
	uint64_t sliceCounter;
	bool sliceDirty;

	SceneFrame scene;
	DrawList ui;
	AudioFrame audio;
	Impl* d;
	EpilogueSite site;
	EpilogueState epi;
	bool autopilot;
	std::unique_ptr<Autopilot> pilot;

	App(const App&);
	App& operator=(const App&);
};

// Light rails of an unsolved frame station as thin four dimensional boxes; strength 0..1 per rail.
struct Rail { Convex4 body; double strength; };
// Orientation of an authored view: yaw first, then the listed local rotations.
TOVIEW_API Mat4 ViewFrame(const ViewDef& v);

TOVIEW_API void FrameRails(const FrameDef& f, double residual, std::vector<Rail>& out);

// 16 vertices and 32 edges of the unit hypercube.
TOVIEW_API void HypercubeEdges(std::vector<std::pair<int, int>>& edges);

} // namespace to4
