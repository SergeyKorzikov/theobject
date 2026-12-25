#include "TO4AppImpl.h"

namespace to4
{

static const char* kSlot = "slot0.json";
static const char* kBackup = "slot0.bak.json";
static const char* kConfig = "settings.json";
static const Color4 kWhiteOut(0.93f, 0.94f, 0.935f, 1.f);
static const Color4 kBlack(0.f, 0.f, 0.f, 1.f);

App::App(Host& h)
	: host(h), haveSave(false), chapter(-1), nextIndex(-1), wanted(-1), enterFromSave(false), screen(ScrTitle), returnTo(ScrTitle), tab(0), focus(0), lastFocus(0), confirm(0), capture(-1), captureSlot(0),
	  canvasW(1920), aspect(16.0 / 9.0), pixel(1), accumulator(0), transition(0), clock(0), pointerMoved(false), pointerDown(false), mouseX(0), mouseY(0), focused(true), sliceCounter(0), sliceDirty(false), d(new Impl()), autopilot(false)
{
}
App::~App() { delete d; }

// ---------------------------------------------------------------------------
// Persistence

static bool UsableSave(const SaveData& s)
{
	for (int i = 0; i < kChapters; ++i) if (s.level == ChapterId(i)) return true;
	return false;
}

void App::Start()
{
	std::string t, why;
	if (host.ReadUser(kConfig, t))
	{
		settings.Decode(t);
		JsonValue j;
		std::string err;
		if (JsonValue::Parse(t.data(), t.size(), j, err)) d->learned = (uint32_t)j.Get("learned").Num(0);
	}
	else
	{
		settings.display.res = host.FirstPicture();
		settings.language = host.FirstLanguage() == "ru" ? "ru" : "en";
	}
	haveSave = false;
	if (host.ReadUser(kSlot, t) && SaveCodec::Decode(t, save, why) && UsableSave(save)) haveSave = true;
	if (!haveSave)
	{
		save = SaveData();
		if (host.ReadUser(kBackup, t) && SaveCodec::Decode(t, save, why) && UsableSave(save)) haveSave = true;
		else save = SaveData();
	}
	host.ApplyDisplay(settings.display);
	sim.settings = settings.sim;
	screen = ScrTitle;
	focus = 0;
	wanted = 0;
	d->backdrop = true;
	d->cover = 1;
	d->Cover(0, 1.6, kBlack);
	d->waitSlice = true;
}

void App::SaveSettings()
{
	JsonValue j;
	std::string err, t = settings.Encode();
	if (JsonValue::Parse(t.data(), t.size(), j, err))
	{
		j.Set("learned", JsonValue::MakeNumber(d->learned));
		t = j.Write();
	}
	host.WriteUser(kConfig, t);
}

bool App::WriteSave()
{
	save.build = "theobject-1.0";
	const std::string t = SaveCodec::Encode(save);
	std::string old, back, why;
	SaveData probe;
	if (host.ReadUser(kSlot, old) && SaveCodec::Decode(old, probe, why)) host.WriteUser(kBackup, old);
	if (!host.WriteUser(kSlot, t)) return false;
	return host.ReadUser(kSlot, back) && back == t;
}

void App::StoreCheckpoint()
{
	SaveCodec::Capture(sim, save);
	if (!WriteSave()) d->notice = "q_savefail";
	haveSave = true;
}

// ---------------------------------------------------------------------------
// Flow

void App::BeginNew()
{
	save = SaveData();
	haveSave = false;
	d->learned = 0;
	d->pending = PendNew;
	wanted = 0;
	d->Cover(1, 0.7, kBlack);
}

void App::BeginContinue()
{
	if (save.epiloguePending) { d->pending = PendEpilogue; d->Cover(1, 0.7, kWhiteOut); return; }
	for (int i = 0; i < kChapters; ++i) if (save.level == ChapterId(i)) wanted = i;
	d->pending = PendContinue;
	d->Cover(1, 0.7, kBlack);
}

void App::JumpTo(int index)
{
	wanted = ClampT(index, 0, kChapters - 1);
	d->pending = PendJump;
	d->pendingArg = wanted;
	d->Cover(1, 0.05, kBlack);
}

void App::JumpOutside()
{
	d->pending = PendEpilogue;
	d->Cover(1, 0.05, Color4(1, 1, 1, 1));
}

static int AxisOf(char c) { return c == 'r' ? BR : (c == 'u' ? BU : (c == 'f' ? BF : BN)); }

Mat4 ViewFrame(const ViewDef& v)
{
	Mat4 b;
	RotateColumns(b, BR, BF, -v.yawDeg * kDeg);
	for (size_t i = 0; i < v.turns.size(); ++i) RotateColumns(b, AxisOf(v.turns[i].first[0]), AxisOf(v.turns[i].first[1]), v.turns[i].second * kDeg);
	return b;
}

bool App::Review(int view)
{
	d->review = false;
	if (view < 0 || !world || d->pending != PendNone || view >= (int)world->m.views.size()) return false;
	const ViewDef& v = world->m.views[view];
	sim.s.p = v.p;
	sim.s.b = ViewFrame(v);
	sim.s.pitch = v.pitchDeg * kDeg;
	if (sim.Free4()) { sim.s.pitch = 0; RotateColumns(sim.s.b, BF, BU, v.pitchDeg * kDeg); }
	prev = cur = d->vis = TakeSnapshot(sim);
	d->visValid = true;
	d->review = true;
	d->moodValid = false;
	d->cover = d->coverTarget = 0;
	screen = ScrPlay;
	return true;
}

int App::WantedChapter() const
{
	if (wanted < 0) return -1;
	if (nextWorld && nextIndex == wanted) return -1;
	if (world && chapter == wanted) return -1;
	return wanted;
}

void App::GiveChapter(int index, const std::shared_ptr<const World>& w)
{
	nextWorld = w;
	nextIndex = index;
}

void App::ChapterFailed(int, const std::string& err)
{
	d->loadError = true;
	d->notice = "q_datafail";
	(void)err;
}

void App::EnterChapter(int index, bool fromSave)
{
	if (nextWorld && nextIndex == index) world = nextWorld;
	nextWorld.reset();
	nextIndex = -1;
	chapter = index;
	wanted = -1;
	d->outside = false;
	sim.settings = settings.sim;
	sim.Enter(world.get(), AbilityMask(world->m.abilities));
	if (fromSave && save.level == world->m.id)
	{
		std::string why;
		if (!SaveCodec::Apply(save, sim, why)) d->notice = why == "manifest" ? "q_updated" : "q_loadfail";
	}
	prev = cur = d->vis = TakeSnapshot(sim);
	d->visValid = true;
	shown = cur;
	presented = Section();
	flying = Section();
	meshFrame = cur.b;
	meshN = cur.b.c[BN];
	accumulator = 0;
	pilot.reset(autopilot ? new Autopilot(*world) : nullptr);
	// per chapter transient state
	const uint32_t learned = d->learned;
	const uint64_t seed = d->seed;
	d->mapValid = d->moodValid = false;
	d->zoom = 1;
	d->pan = Vec2();
	for (int i = 0; i < 6; ++i) d->pairGlow[i] = d->pairArc[i] = d->objGlow[i] = d->objArc[i] = 0;
	d->shiftGlow = d->upGlow = d->contact = d->gatePulse = d->reject = d->fitFlash = d->aim = 0;
	d->trail.clear();
	d->shiftSum = d->upSum = d->walkSum = d->lookSum = d->idle = d->hintQuiet = 0;
	for (int i = 0; i < 4; ++i) d->turnSum[i] = 0;
	d->hintAlpha = 0;
	d->hintKind = -1;
	d->mentor.Reset(world.get());
	d->guide = Guide();
	d->help = d->lead = d->stay = d->ring = d->ringGood = d->gauge = d->wayAlpha = d->offer = d->upright = d->tilted = d->chapterTime = 0;
	d->strong = false;
	d->dripNext.assign(world->m.sounds.size(), 2.0);
	d->loopGain.assign(world->m.sounds.size(), 0.0);
	d->learned = learned;
	d->seed = seed;
	d->waitSlice = true;
	d->hudFade = 1;
	held.clear();
	pressed.clear();
}

void App::LeaveChapter()
{
	const std::string id = world->m.id;
	if (std::find(save.completed.begin(), save.completed.end(), id) == save.completed.end()) save.completed.push_back(id);
	if (chapter == kChapters - 1)
	{
		save.epiloguePending = true;
		WriteSave();
		d->pending = PendEpilogue;
		d->Cover(1, 0.65, Color4(1, 1, 1, 1));
		return;
	}
	wanted = chapter + 1;
	d->pending = PendNext;
	d->Cover(1, 0.55, kWhiteOut);
}

void App::BackToTitle()
{
	d->pending = PendTitle;
	d->Cover(1, 0.5, kBlack);
}

// ---------------------------------------------------------------------------
// Input

int App::ActionOf(const std::string& k) const
{
	for (int i = 0; i < ActCount; ++i) if (settings.keys.key[i][0] == k || settings.keys.key[i][1] == k) return i;
	return -1;
}

bool App::KeyHeld(int action) const
{
	for (int s = 0; s < 2; ++s)
	{
		const std::string& k = settings.keys.key[action][s];
		if (!k.empty() && std::find(held.begin(), held.end(), k) != held.end()) return true;
	}
	return false;
}

InputFrame App::Collect()
{
	InputFrame in;
	for (int a = 0; a < ActCount; ++a)
	{
		if (KeyHeld(a)) in.held |= 1u << a;
		for (size_t i = 0; i < pressed.size(); ++i)
			if (pressed[i] == settings.keys.key[a][0] || pressed[i] == settings.keys.key[a][1]) in.pressed |= 1u << a;
	}
	in.mouseX = mouseX;
	in.mouseY = mouseY;
	return in;
}

void App::OnMouse(double dx, double dy)
{
	if (screen == ScrPlay || screen == ScrEpilogue) { mouseX += dx; mouseY += dy; }
}
void App::OnPointer(double x, double y)
{
	if (std::fabs(pointer.x - x) + std::fabs(pointer.y - y) > 0.5) pointerMoved = true;
	pointer = Vec2(x, y);
}
void App::OnWheel(double v)
{
	if (screen == ScrMap) d->zoom = ClampT(d->zoom * std::pow(1.15, v), 0.5, 8.0);
	else if (screen == ScrSettings && tab == 5) d->scroll = MaxT(0.0, d->scroll - v * 88.0);
}
void App::OnFocus(bool f)
{
	if (focused == f) return;
	focused = f;
	held.clear();
	pressed.clear();
	mouseX = mouseY = 0;
	if (!f && (screen == ScrPlay || (screen == ScrEpilogue && !epi.ending)) && d->pending == PendNone) { screen = ScrPause; focus = 0; transition = 0; }
}

void App::OnKey(const std::string& k, bool down)
{
	std::vector<std::string>::iterator it = std::find(held.begin(), held.end(), k);
	if (!down)
	{
		if (it != held.end()) held.erase(it);
		if (k == "LeftMouseButton") { pointerDown = false; d->dragging = false; }
		return;
	}
	const bool repeat = it != held.end();
	if (!repeat) held.push_back(k);
	if (k == "LeftMouseButton") pointerDown = true;

	if (capture >= 0)
	{
		if (repeat) return;
		const int a = capture;
		capture = -1;
		if (k == "Escape") return;
		if (k == "Tab") return;
		const int other = settings.keys.Conflict(a, k);
		const std::string mine = settings.keys.key[a][captureSlot];
		if (other >= 0)
		{
			// swap: the other command takes the key that is being replaced, so nothing stays without a key
			for (int s = 0; s < 2; ++s) if (settings.keys.key[other][s] == k) settings.keys.key[other][s] = mine;
			Bindings def;
			def.Defaults();
			if (settings.keys.key[other][0].empty() && settings.keys.key[other][1].empty()) settings.keys.key[other][0] = def.key[other][0] == k ? std::string() : def.key[other][0];
		}
		settings.keys.key[a][captureSlot] = k;
		return;
	}
	if (k == "Escape") { if (!repeat) Back(); return; }
	if (k == "Tab" && (screen == ScrPlay || screen == ScrMap))
	{
		if (repeat || d->pending != PendNone) return;
		if (screen == ScrPlay && d->visValid) { screen = ScrMap; d->learned |= 1u << HintTab; }
		else screen = ScrPlay;
		transition = 0;
		held.clear();
		pressed.clear();
		return;
	}
	if (screen == ScrPlay) { if (!repeat) pressed.push_back(k); return; }
	if (screen == ScrEpilogue) return;

	// menus
	const int n = (int)items.size();
	const bool prevKey = k == "Up" || k == "W", nextKey = k == "Down" || k == "S" || k == "Tab";
	if ((prevKey || nextKey) && n > 0)
	{
		int f = focus;
		for (int i = 0; i < n; ++i)
		{
			f = (f + (nextKey ? 1 : n - 1)) % n;
			if (items[f].enabled) break;
		}
		if (f != focus) { focus = f; AudioShot s; s.sound = "UI_Focus"; s.gain = settings.audio.ui; d->queue.push_back(s); }
		return;
	}
	if (focus >= 0 && focus < n)
	{
		const int id = items[focus].id;
		if (k == "Left" || k == "A") Adjust(id, -1);
		else if (k == "Right" || k == "D") Adjust(id, 1);
		else if (!repeat && (k == "Enter" || k == "SpaceBar")) Activate(id);
	}
	if (k == "LeftMouseButton" && !repeat)
		for (int i = 0; i < n; ++i)
		{
			const Item& q = items[i];
			if (!q.enabled || pointer.x < q.x || pointer.x > q.x + q.w || pointer.y < q.y || pointer.y > q.y + q.h) continue;
			focus = i;
			if (q.frac >= 0) return; // sliders follow the pointer in DrawUi
			Activate(q.id);
			return;
		}
}

// ---------------------------------------------------------------------------
// Simulation

void App::TickSim(const InputFrame& in)
{
	prev = cur;
	const Vec4 p0 = sim.s.p;
	const int mode = sim.s.mode;
	if (in.Pressed(ActHint))
	{
		d->learned |= 1u << HintHelp;
		d->help = d->help > 0.0 ? 0.0 : (mode == ModeNavigation ? 25.0 : 600.0);
		if (d->help > 0.0) d->idle = 0;
	}
	if (in.Held(ActStraighten) && mode == ModeNavigation) d->learned |= 1u << HintLevel;
	sim.Step(in);
	cur = TakeSnapshot(sim);
	const double moved = (sim.s.p - p0).Len();
	d->walkSum += moved;
	d->lookSum += std::fabs(sim.activeTurn[0]) + std::fabs(in.mouseY) * settings.sim.mouseSensitivity;
	// indicators follow what really happened, not the key state
	const double along = sim.lastMove.Dot(sim.s.b.c[BN]);
	const int want = (in.Held(ActMoveNPos) ? 1 : 0) - (in.Held(ActMoveNNeg) ? 1 : 0);
	if (mode == ModeNavigation && want != 0 && (sim.abilities & AbMoveN))
	{
		if (d->shiftSign != want || d->shiftGlow < 0.05) { d->shiftFrom = p0; }
		d->shiftSign = want;
		d->shiftGlow = 1.0;
		d->shiftBlocked = std::fabs(along) < 0.25 * std::fabs(sim.lastWish.Dot(sim.s.b.c[BN]));
		d->shiftSum += std::fabs(along);
	}
	if (sim.Free4() && mode == ModeNavigation && (in.Held(ActMoveUPos) != in.Held(ActMoveUNeg))) { d->upGlow = 1.0; d->upSum += std::fabs(sim.lastMove.Dot(sim.s.b.c[BU])); }
	for (int i = 0; i < 6; ++i)
	{
		const double a = sim.activeTurn[i];
		if (a != 0.0)
		{
			if (d->pairGlow[i] < 0.05 || a * d->pairArc[i] < 0.0) d->pairArc[i] = 0.0;
			d->pairArc[i] = ClampT(d->pairArc[i] + a, -170.0, 170.0);
			d->pairGlow[i] = 1.0;
			if (i >= 2) d->turnSum[i - 2] += std::fabs(a);
		}
		const double o = sim.activeObj[i];
		if (o != 0.0)
		{
			if (d->objGlow[i] < 0.05 || o * d->objArc[i] < 0.0) d->objArc[i] = 0.0;
			d->objArc[i] = ClampT(d->objArc[i] + o, -170.0, 170.0);
			d->objGlow[i] = 1.0;
		}
	}
	for (size_t i = 0; i < sim.events.size(); ++i)
	{
		const SimEvent& e = sim.events[i];
		switch (e.type)
		{
		case EvContact: if (e.value > 0.5) d->contact = 0.15; break;
		case EvCheckpoint: StoreCheckpoint(); d->idle = 0; break;
		case EvDiscover: d->idle = 0; break;
		case EvGateCommit:
			d->gatePulse = 6.0;
			d->pulseGate = e.id;
			d->idle = 0;
			d->help = 0;
			// the first times the way to the opened barrier is shown without asking
			if (chapter <= 5) d->lead = 12.0;
			d->learned |= 1u << StationHint(sim, mode == ModeInsert ? (int)ModeObject : mode);
			break;
		case EvGateOpened:
			// The solved station is a safe place as well: keep the result when nothing overlaps the moving barrier.
			if (sim.CommitHere()) StoreCheckpoint();
			break;
		case EvFrameRejected:
		case EvCompassReject: d->reject = 0.35; break;
		case EvFitRejected: d->reject = 0.35; d->fitFlash = 1.2; d->fit = sim.KeyFit(e.id); break;
		case EvCompassAccept: d->idle = 0; d->stay = 0; break;
		case EvGrab: d->learned |= 1u << HintInteract; break;
		case EvLevelExit: LeaveChapter(); break;
		default: break;
		}
	}
}

void App::Advance(double dt, double pw, double ph)
{
	dt = ClampT(dt, 0.0, 0.25);
	aspect = ClampT(MaxT(1.0, pw) / MaxT(1.0, ph), 1.0, 4.0);
	canvasW = 1080.0 * aspect;
	pixel = MaxT(0.2, ph / 1080.0);
	clock += dt;
	transition += dt;

	// cover and pending changes
	d->cover = Toward(d->cover, (d->waitSlice && d->coverTarget < 0.5) ? d->cover : d->coverTarget, dt * d->coverRate);
	if (d->pending != PendNone && d->cover >= 0.999)
	{
		const int p = d->pending;
		const bool ready = wanted < 0 || (nextWorld && nextIndex == wanted) || (world && chapter == wanted);
		if (p == PendTitle)
		{
			d->pending = PendNone;
			d->backdrop = true;
			screen = ScrTitle;
			d->outside = false;
			focus = 0;
			transition = 0;
			wanted = 0;
			d->visValid = false;
			epi = EpilogueState();
			d->Cover(0, 1.0, kBlack);
			d->waitSlice = true;
		}
		else if (p == PendEpilogue)
		{
			d->pending = PendNone;
			screen = ScrEpilogue;
			d->outside = true;
			transition = 0;
			epi = EpilogueState();
			epi.p = site.start;
			epi.yaw = site.startYaw;
			wanted = -1;
			d->backdrop = false;
			d->epiCover = 0.6;
			d->Cover(0, 1.5, Color4(1, 1, 1, 1));
			d->waitSlice = false;
			held.clear();
		}
		else if (p == PendEnd)
		{
			d->pending = PendNone;
			BackToTitle();
			d->cover = 1;
		}
		else if (ready && !d->loadError)
		{
			d->pending = PendNone;
			d->backdrop = false;
			const int idx = wanted >= 0 ? wanted : chapter;
			EnterChapter(idx, p == PendContinue);
			if (p != PendContinue)
			{
				SaveCodec::Capture(sim, save);
				if (p != PendJump && !WriteSave()) d->notice = "q_savefail";
				haveSave = true;
			}
			screen = ScrPlay;
			transition = 0;
			d->Cover(0, 1.4, d->coverColor);
		}
	}
	else if (d->backdrop && screen == ScrTitle && d->pending == PendNone && !d->visValid && ((nextWorld && nextIndex == 0) || (world && chapter == 0)))
	{
		// quiet early architecture behind the title, independent of the progress
		EnterChapter(0, false);
		d->backdrop = true;
		for (size_t i = 0; i < world->m.views.size(); ++i)
		{
			const ViewDef& v = world->m.views[i];
			if (v.id != "title" && i != 0) continue;
			sim.s.p = v.p;
			sim.s.b = ViewFrame(v);
			sim.s.pitch = v.pitchDeg * kDeg;
			if (v.id == "title") break;
		}
		prev = cur = d->vis = TakeSnapshot(sim);
		d->cover = 1;
		d->Cover(0, 1.8, kBlack);
	}
	if (!d->notice.empty() && d->cover < 0.5 && confirm == AskNone && (screen == ScrPlay || screen == ScrTitle))
	{
		confirm = d->notice == "q_loadfail" || d->notice == "q_updated" ? AskLoadNotice : (d->notice == "q_datafail" ? AskDataFailed : AskSaveFailed);
		returnTo = screen;
		screen = ScrConfirm;
		focus = 0;
		transition = 0;
	}

	// fixed step simulation
	if (d->review) { mouseX = mouseY = 0; pressed.clear(); accumulator = 0; d->vis = cur; }
	else if (screen == ScrPlay && world && !d->backdrop && d->pending == PendNone && !d->waitSlice)
	{
		accumulator = MinT(accumulator + dt, 0.12);
		while (accumulator >= kTick && screen == ScrPlay && d->pending == PendNone)
		{
			InputFrame in = Collect();
			if (pilot)
			{
				const InputFrame a = pilot->Next(sim);
				in = a;
				if (pilot->Failed()) pilot.reset();
			}
			mouseX = mouseY = 0;
			pressed.clear();
			TickSim(in);
			accumulator -= kTick;
		}
		d->vis = Blend(prev, cur, accumulator / kTick, sim.Free4());
		d->visValid = true;
	}
	else
	{
		if (screen != ScrEpilogue) { mouseX = mouseY = 0; pressed.clear(); }
		if (world && d->visValid && !d->backdrop && d->pending != PendNone) d->vis = cur;
		accumulator = 0;
	}
	if (screen == ScrEpilogue) StepEpilogue(dt);
	// keep the next chapter ready in the background
	if (screen == ScrPlay && world && !d->backdrop && d->pending == PendNone && wanted < 0 && chapter + 1 < kChapters && transition > 6.0 && !nextWorld) wanted = chapter + 1;

	UpdateScene(dt);
	UpdateMap(dt, shown);
	UpdateHints(dt);
	UpdateGuide(dt);
	UpdateAudio(dt);
	DrawUi();
	// requests made by input callbacks and by this frame are handed over together
	audio.shots.swap(d->queue);
	d->queue.clear();
	pointerMoved = false;
}

bool App::WantsCursor() const { return !(screen == ScrPlay || screen == ScrEpilogue || screen == ScrEnd); }

// ---------------------------------------------------------------------------
// Section streaming and camera

static bool SameGates(const std::vector<double>& a, const std::vector<double>& b)
{
	if (a.size() != b.size()) return false;
	for (size_t i = 0; i < a.size(); ++i) if (std::fabs(a[i] - b[i]) > 1e-9) return false;
	return true;
}
static bool SameNormal(const Vec4& a, const Vec4& b) { return (a - b).Len2() < 1e-16; }

SliceJob App::NextSlice()
{
	SliceJob j;
	if (!world || !d->visValid || flying.id != 0 || d->outside) return j;
	const Snapshot& v = d->vis;
	const Vec4 n = v.b.c[BN];
	const Vec4 eye = v.p + Vec4(0, sim.Free4() ? 0.0 : sim.Shape().eye, 0, 0);
	bool need = !presented.valid || !SameNormal(n, presented.m.c[BN]) || std::fabs((v.p - presented.anchor).Dot(n)) > 1e-7 || !SameGates(v.gateOpen, presented.gates);
	if (!need && (eye - d->lodEye).Len() > 5.0) need = true; // refresh the tessellation around the viewer
	if (!need) return j;
	if (!presented.valid) { meshFrame = v.b; meshN = n; }
	else if (!SameNormal(n, meshN)) { ParallelTransport(meshFrame, meshN, n); meshN = n; }
	meshFrame.c[BN] = n;
	// keep the frame orthonormal with the section normal as the master column
	if (!sim.Free4()) meshFrame.c[BU] = Vec4(0, 1, 0, 0);
	static const int order[3] = {BU, BF, BR};
	for (int i = 0; i < 3; ++i)
	{
		Vec4 q = meshFrame.c[order[i]];
		for (int pass = 0; pass < 2; ++pass)
		{
			q -= n * q.Dot(n);
			for (int k = 0; k < i; ++k) q -= meshFrame.c[order[k]] * q.Dot(meshFrame.c[order[k]]);
		}
		meshFrame.c[order[i]] = q.Unit();
	}
	j.id = ++sliceCounter;
	j.world = world;
	j.snap = v;
	// The viewer keeps his local coordinates when the section moves or turns: static geometry does not jump between frames.
	Vec4 anchor = v.p;
	if (presented.valid)
	{
		const Vec4 q = presented.m.MulT(v.p - presented.anchor);
		anchor = v.p - meshFrame.c[BR] * q.v[BR] - meshFrame.c[BU] * q.v[BU] - meshFrame.c[BF] * q.v[BF];
	}
	j.rq.anchor = anchor;
	j.rq.m = meshFrame;
	const Vec4 le = meshFrame.MulT(eye - anchor);
	j.rq.eye = Vec3(le.v[0], le.v[1], le.v[2]);
	static const double lod[3] = {0.4, 0.8, 1.1}; // larger = finer light tessellation
	j.rq.lod = lod[ClampT(settings.display.quality, 0, 2)];
	j.rq.gateOffset.resize(world->m.gates.size());
	for (size_t i = 0; i < j.rq.gateOffset.size(); ++i) j.rq.gateOffset[i] = world->m.gates[i].open * Smooth01(v.gateOpen[i]);
	flying.id = j.id;
	flying.anchor = anchor;
	flying.m = meshFrame;
	flying.gates = v.gateOpen;
	flying.snap = v;
	flying.valid = true;
	d->lodEye = eye;
	return j;
}

void App::SliceDone(uint64_t id)
{
	if (id == 0 || id != flying.id) return; // a result of a chapter that has already been left
	presented = flying;
	flying = Section();
	d->waitSlice = false;
}

void App::BuildLoose(const Snapshot& s)
{
	scene.loose.clear();
	if (!presented.valid) return;
	for (size_t i = 0; i < world->m.keys.size() && i < s.keys.size(); ++i)
	{
		const KeyDef& k = world->m.keys[i];
		const Vec4 c = k.home + (k.socket - k.home) * Smooth01(s.keys[i].slide);
		MeshSection ms;
		ms.mat = k.mat;
		ms.group = k.group;
		AppendConvexSection(MakeBox(c, s.keys[i].o, k.half), presented.anchor, presented.m, c, s.keys[i].o, k.probe, ms);
		if (!ms.i.empty()) scene.loose.push_back(ms);
	}
	std::vector<Rail> rails;
	for (size_t i = 0; i < world->m.frames.size() && i < s.frameDone.size(); ++i)
	{
		const FrameDef& f = world->m.frames[i];
		if (s.frameDone[i] || (f.dock - s.p).Len() > 22.0) continue;
		// residual of the presented state, so that light and picture belong together
		double r = 0;
		for (int k = 0; k < 3; ++k)
			for (int q = -1; q <= 1; q += 2) r = MaxT(r, std::fabs(s.b.c[BN].Dot(f.center + f.target.c[k] * (f.halfLen * q) - s.p)));
		FrameRails(f, r / f.tol, rails);
		const bool active = s.mode == ModeFrame && s.station == (int)i;
		MeshSection ms;
		ms.mat = -1;
		ms.group = f.group;
		for (size_t q = 0; q < rails.size(); ++q)
		{
			const double v = rails[q].strength * (active ? 1.0 : 0.55);
			Vec3 probe[8];
			for (int k = 0; k < 8; ++k) probe[k] = Vec3(v, v, v);
			AppendConvexSection(rails[q].body, presented.anchor, presented.m, f.center, f.target, probe, ms);
		}
		if (!ms.i.empty()) scene.loose.push_back(ms);
	}
}

void App::UpdateScene(double dt)
{
	scene.time = clock;
	scene.epilogue = d->outside;
	scene.fade = d->cover;
	scene.fadeColor = d->coverColor;
	// the ordinary world is seen through a calmer lens
	const double lens = scene.epilogue ? MinT(settings.display.hfov, 76.0) : settings.display.hfov;
	const double vf = std::atan(std::tan(lens * 0.5 * kDeg) / (16.0 / 9.0));
	scene.hfov = ClampT(2.0 * std::atan(std::tan(vf) * aspect) / kDeg, 60.0, 130.0);
	if (scene.epilogue)
	{
		scene.active = false;
		scene.eye = epi.p + Vec3(0, 1.62, 0);
		const double y = epi.yaw * kDeg, p = epi.pitch * kDeg;
		scene.forward = Vec3(std::sin(y) * std::cos(p), std::sin(p), std::cos(y) * std::cos(p));
		scene.up = Vec3(-std::sin(y) * std::sin(p), std::cos(p), -std::cos(y) * std::sin(p));
		scene.exposure = settings.display.brightness;
		scene.fogColor = Vec3(.43, .47, .53);
		scene.fogDensity = 0.0016;
		scene.tint = Vec3(1, 1, 1);
		scene.bloom = .25;
		scene.vignette = .18;
		scene.lights.clear(); scene.balls.clear(); scene.loose.clear();
		return;
	}
	if (!world || !d->visValid) { scene.active = false; return; }

	// Displayed state: the simulation state projected into the section that is really on screen.
	if (presented.valid)
	{
		const Vec4 n = presented.m.c[BN];
		if (SameNormal(n, d->vis.b.c[BN]))
		{
			shown = d->vis;
			shown.p = d->vis.p - n * (d->vis.p - presented.anchor).Dot(n);
			shown.gateOpen = presented.gates;
		}
		else shown = presented.snap;
	}
	else shown = d->vis;
	scene.active = presented.valid;
	scene.slice = presented.id;
	scene.m = presented.valid ? presented.m : meshFrame;
	scene.anchor = presented.valid ? presented.anchor : shown.p;
	const bool free4 = sim.Free4();
	const Vec4 eye4 = shown.p + (free4 ? Vec4() : Vec4(0, sim.Shape().eye + shown.eyeLift, 0, 0));
	const Vec4 e = scene.m.MulT(eye4 - scene.anchor);
	scene.eye = Vec3(e.v[0], e.v[1], e.v[2]);
	const double pt = free4 ? 0.0 : shown.pitch;
	const Vec4 fw = scene.m.MulT(shown.b.c[BF] * std::cos(pt) + shown.b.c[BU] * std::sin(pt));
	const Vec4 up = scene.m.MulT(shown.b.c[BU] * std::cos(pt) - shown.b.c[BF] * std::sin(pt));
	scene.forward = Vec3(fw.v[0], fw.v[1], fw.v[2]);
	scene.up = Vec3(up.v[0], up.v[1], up.v[2]);

	// light adaptation between spaces
	const int g = sim.GroupAt(shown.p);
	const GroupDef& gd = world->m.groups[g >= 0 ? g : 0];
	const MoodDef& md = world->m.moods[ClampT(gd.mood, 0, (int)world->m.moods.size() - 1)];
	const double k = d->moodValid ? 1.0 - std::exp(-dt / 0.55) : 1.0;
	d->moodValid = true;
	d->exposure = std::exp(LerpD(std::log(MaxT(1e-4, d->exposure)), std::log(MaxT(1e-4, gd.exposure * md.exposure)), k));
	d->fog = d->fog * (1 - k) + md.fogColor * k;
	d->tint = d->tint * (1 - k) + md.tint * k;
	d->fogDensity = LerpD(d->fogDensity, md.fogDensity, k);
	d->bloom = LerpD(d->bloom, md.bloom, k);
	d->vignette = LerpD(d->vignette, md.vignette, k);
	scene.exposure = d->exposure * settings.display.brightness;
	scene.fogColor = d->fog;
	scene.fogDensity = d->fogDensity;
	scene.tint = d->tint;
	scene.bloom = d->bloom;
	scene.vignette = d->vignette;

	scene.lights.clear();
	for (size_t i = 0; i < world->m.lights.size(); ++i)
	{
		const LightDef& l = world->m.lights[i];
		if (l.rank == 0 || settings.display.quality > 0 || l.rank >= 3)
		{
			const Vec4 q = l.c - scene.anchor;
			const double h = q.Dot(scene.m.c[BN]);
			if (std::fabs(h) >= l.radius) continue;
			SceneLight s;
			const Vec4 c = scene.m.MulT(q), dd = scene.m.MulT(l.dir);
			s.p = Vec3(c.v[0], c.v[1], c.v[2]);
			s.dir = Vec3(dd.v[0], dd.v[1], dd.v[2]);
			s.spot = l.dir.Len2() > 0.5;
			if (s.spot && s.dir.Len() < 0.3) continue;
			s.dir = s.dir.Unit();
			s.color = l.color;
			s.candela = l.candela * Smooth01(1.0 - std::fabs(h) / l.radius);
			s.radius = std::sqrt(l.radius * l.radius - h * h);
			s.inner = l.inner;
			s.outer = l.outer;
			s.shadow = l.shadow && settings.display.quality > 0;
			scene.lights.push_back(s);
		}
	}
	scene.balls.clear();
	for (size_t i = 0; i < world->m.spheres.size(); ++i)
	{
		const SphereDef& s = world->m.spheres[i];
		const Vec4 q = s.c - scene.anchor;
		const double h = q.Dot(scene.m.c[BN]);
		if (std::fabs(h) >= s.r) continue;
		SceneBall b;
		const Vec4 c = scene.m.MulT(q);
		b.index = (int)i;
		b.p = Vec3(c.v[0], c.v[1], c.v[2]);
		b.r = std::sqrt(s.r * s.r - h * h);
		b.mat = s.mat;
		scene.balls.push_back(b);
	}
	BuildLoose(shown);
}

} // namespace to4
