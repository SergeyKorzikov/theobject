// Title, pause, settings, confirmations. One list, one focus, no cards.
#include "TO4AppImpl.h"
#include "TO4Version.h"

#include <cstdio>

namespace to4
{

static std::string Fmt(const char* f, double v)
{
	char b[48];
	std::snprintf(b, sizeof(b), f, v);
	return b;
}

void App::DrawUi()
{
	ui.Reset();
	items.clear();
	if (d->review) return;
	const double a = settings.access.reduceMotion ? 1.0 : Smooth01(transition / 0.18);
	switch (screen)
	{
	case ScrPlay:
		if (world && !d->backdrop) DrawHud(shown, (1.0 - d->cover) * d->hudFade);
		break;
	case ScrTitle: DrawTitle(); break;
	case ScrPause: DrawPause(); break;
	case ScrMap: DrawMapScreen(); break;
	case ScrSettings: DrawSettings(); break;
	case ScrConfirm: DrawConfirm(); break;
	case ScrEpilogue:
		// the orientation instruments of the last chapter leave the view
		if (world && epi.time < 1.5 && d->mapValid) { const double h = 1.0 - epi.time / 1.5; DrawHud(shown, h * h * 0.6); }
		break;
	default: break;
	}
	(void)a;

	// pointer: hover gives focus, sliders follow a pressed button
	if (WantsCursor())
	{
		int over = -1;
		for (size_t i = 0; i < items.size(); ++i)
		{
			const Item& q = items[i];
			if (q.enabled && pointer.x >= q.x && pointer.x <= q.x + q.w && pointer.y >= q.y && pointer.y <= q.y + q.h) over = (int)i;
		}
		if (pointerMoved && over >= 0 && over != focus && !pointerDown)
		{
			focus = over;
			if (d->uiCool <= 0) { AudioShot s; s.sound = "UI_Focus"; s.gain = settings.audio.ui * settings.audio.master * 0.8; d->queue.push_back(s); d->uiCool = 0.08; }
		}
		if (pointerDown && focus >= 0 && focus < (int)items.size() && items[focus].frac >= 0)
		{
			const Item q = items[focus];
			if (pointer.y >= q.y - 30 && pointer.y <= q.y + q.h + 30)
			{
				const double f = ClampT((pointer.x - q.x) / MaxT(1.0, q.w), 0.0, 1.0);
				if (std::fabs(f - q.frac) > 0.002) Adjust(q.id, 1000.0 + f);
			}
		}
	}
}

// A vertical list; items receive their hit boxes.
void App::List(std::vector<Item>& v, double x, double y, double step, double size)
{
	for (size_t i = 0; i < v.size(); ++i)
	{
		Item q = v[i];
		const int index = (int)items.size();
		const bool on = index == focus;
		const double yy = y + step * (double)i;
		q.x = x - 34; q.y = yy - step * 0.62; q.w = MaxT(260.0, host.TextWidth(q.label, size, 400) + 60.0); q.h = MaxT(44.0, step);
		const Color4 c = !q.enabled ? kDisabled.Fade(0.8) : (on ? kTextMain : kTextSecond);
		if (on) ui.Disc(Vec2(x - 22, yy - size * 0.30), 3.6, kTextMain);
		ui.Text(x, yy, q.label, size, c);
		items.push_back(q);
	}
}

void App::DrawTitle()
{
	const std::string& L = settings.language;
	const double a = settings.access.reduceMotion ? 1.0 : Smooth01(transition / 0.5);
	ui.blur = 1.0;
	ui.Rect(0, 0, canvasW, 1080, kInk.Fade(0.46));
	const double x = canvasW * 0.075;
	ui.Text(x, 300, Tr(L, "title"), 58, kTextMain.Fade(a), 0, 300, 3.0);
	std::vector<Item> v;
	struct Add { static void To(std::vector<Item>& q, const char* t, int id, bool en = true) { Item i; i.label = t; i.id = id; i.enabled = en; q.push_back(i); } };
	if (haveSave) Add::To(v, Tr(L, "continue"), ItContinue);
	Add::To(v, Tr(L, "new"), ItNew);
	Add::To(v, Tr(L, "settings"), ItSettings);
	Add::To(v, Tr(L, "quit"), ItQuit);
	List(v, x, 446, 48, 27);
	Mat4 b;
	DrawTesseract(Vec2(canvasW * 0.745, 552), 205, b, 0.85 * a);
	ui.Text(x, 1010, TO4_VERSION, 17, kTextSecond.Fade(0.6 * a));
}

void App::DrawPause()
{
	const std::string& L = settings.language;
	const double a = settings.access.reduceMotion ? 1.0 : Smooth01(transition / 0.15);
	ui.blur = a;
	ui.Rect(0, 0, canvasW, 1080, kInk.Fade(0.60 * a));
	const double x = canvasW * 0.075;
	char no[16];
	std::snprintf(no, sizeof(no), "%02d", MaxT(0, chapter) + 1);
	if (!d->outside)
	{
		ui.Text(x, 348, no, 19, kTextSecond.Fade(a));
		ui.Line(Vec2(x + 34, 342), Vec2(x + 62, 342), kTextSecond.Fade(a * 0.7), 1.2);
	}
	std::vector<Item> v;
	static const struct { const char* t; int id; } rows[4] = {{"resume", ItResume}, {"settings", ItSettings}, {"restart", ItRestart}, {"totitle", ItTitle}};
	for (int i = 0; i < 4; ++i) { if (d->outside && rows[i].id == ItRestart) continue; Item q; q.label = Tr(L, rows[i].t); q.id = rows[i].id; v.push_back(q); }
	List(v, x, 446, 48, 27);
	// orientation at the moment of the pause, frozen
	if (!d->outside && world) { DrawTesseract(Vec2(canvasW * 0.53, 520), 150, shown.b, 0.8 * a); DrawControls(canvasW * 0.80, 520, a); }
}

void App::DrawConfirm()
{
	const std::string& L = settings.language;
	const double a = settings.access.reduceMotion ? 1.0 : Smooth01(transition / 0.15);
	ui.blur = a;
	ui.Rect(0, 0, canvasW, 1080, kInk.Fade(0.70 * a));
	const double x = canvasW * 0.075;
	const char *q = "", *q2 = nullptr, *yes = "confirm", *no = "cancel";
	switch (confirm)
	{
	case AskNew: q = "q_new"; break;
	case AskRestart: q = "q_restart"; break;
	case AskTitle: q = "q_title"; q2 = "q_title2"; break;
	case AskSaveFailed: q = "q_savefail"; yes = "retry"; break;
	case AskLoadNotice: q = d->notice == "q_updated" ? "q_updated" : "q_loadfail"; yes = "ok"; no = nullptr; break;
	case AskDataFailed: q = "q_datafail"; yes = "retry"; no = "quit"; break;
	default: break;
	}
	ui.Text(x, 360, Tr(L, q), 30, kTextMain.Fade(a));
	if (q2) ui.Text(x, 398, Tr(L, q2), 20, kTextSecond.Fade(a));
	std::vector<Item> v;
	Item i;
	if (no) { i.label = Tr(L, no); i.id = ItNo; v.push_back(i); }
	i.label = Tr(L, yes); i.id = ItYes; v.push_back(i);
	List(v, x, 470, 48, 27);
}

void App::DrawSettings()
{
	const std::string& L = settings.language;
	const double a = settings.access.reduceMotion ? 1.0 : Smooth01(transition / 0.15);
	ui.blur = 1.0;
	ui.Rect(0, 0, canvasW, 1080, kInk.Fade(0.66));
	const double x = canvasW * 0.075, rx = canvasW * 0.43, rw = canvasW * 0.465;
	ui.Text(x, 250, Tr(L, "settings"), 44, kTextMain.Fade(a), 0, 300);
	std::vector<Item> v;
	static const struct { const char* t; int id; } tabs[5] = {{"controls", ItTabControls}, {"display", ItTabDisplay}, {"audio", ItTabAudio}, {"access", ItTabAccess}, {"language", ItTabLanguage}};
	for (int i = 0; i < 5; ++i) { Item q; q.label = Tr(L, tabs[i].t); q.id = tabs[i].id; v.push_back(q); }
	const int cur0 = tab == 5 ? 0 : tab;
	List(v, x, 358, 48, 27);
	ui.Line(Vec2(x, 358 + 48 * cur0 + 9), Vec2(x + host.TextWidth(v[cur0].label, 27, 400), 358 + 48 * cur0 + 9), kAccent.Fade(0.8), 1.4);

	std::vector<Item> r;
	struct Row
	{
		std::vector<Item>& out;
		void Slider(const char* t, int id, double val, double lo, double hi, const std::string& s) { Item q; q.label = t; q.id = id; q.value = s; q.frac = ClampT((val - lo) / (hi - lo), 0.0, 1.0); out.push_back(q); }
		void Choice(const char* t, int id, const std::string& s) { Item q; q.label = t; q.id = id; q.value = s; out.push_back(q); }
	} row = {r};
	const char *on = Tr(L, "on"), *off = Tr(L, "off");
	if (tab == 0)
	{
		row.Slider(Tr(L, "mouse"), ItMouse, settings.sim.mouseSensitivity, .02, .40, Fmt("%.2f", settings.sim.mouseSensitivity));
		row.Slider(Tr(L, "objmouse"), ItObjMouse, settings.sim.objectMouse, .02, .40, Fmt("%.2f", settings.sim.objectMouse));
		row.Slider(Tr(L, "rotspeed"), ItRotSpeed, settings.sim.rotationDegS, 20, 90, Fmt("%.0f\xC2\xB0 / s", settings.sim.rotationDegS));
		row.Slider(Tr(L, "objspeed"), ItObjSpeed, settings.sim.objectDegS, 20, 90, Fmt("%.0f\xC2\xB0 / s", settings.sim.objectDegS));
		row.Choice(Tr(L, "rotmode"), ItRotMode, Tr(L, settings.sim.snap ? "steps" : "continuous"));
		row.Choice(Tr(L, "invert"), ItInvert, settings.sim.invertY ? on : off);
		row.Choice(Tr(L, "bindings"), ItBindings, "\xE2\x80\xBA");
	}
	else if (tab == 1)
	{
		const DisplaySettings& q = edited.display;
		char b[32];
		std::snprintf(b, sizeof(b), "%d \xC3\x97 %d", q.res.w, q.res.h);
		row.Choice(Tr(L, "resolution"), ItResolution, b);
		row.Choice(Tr(L, "window"), ItWindow, Tr(L, q.window == 0 ? "fullscreen" : (q.window == 1 ? "borderless" : "windowed")));
		row.Choice(Tr(L, "vsync"), ItVsync, q.vsync ? on : off);
		row.Choice(Tr(L, "fps"), ItFps, q.fpsLimit ? Fmt("%.0f", q.fpsLimit) : Tr(L, "unlimited"));
		row.Choice(Tr(L, "quality"), ItQuality, Tr(L, q.quality == 0 ? "low" : (q.quality == 1 ? "medium" : "high")));
		row.Slider(Tr(L, "scale"), ItScale, q.resScale, 50, 100, Fmt("%.0f %%", q.resScale));
		row.Slider(Tr(L, "brightness"), ItBrightness, settings.display.brightness, .6, 1.5, Fmt("%.2f", settings.display.brightness));
		row.Slider(Tr(L, "fov"), ItFov, settings.display.hfov, 75, 110, Fmt("%.0f\xC2\xB0", settings.display.hfov));
	}
	else if (tab == 2)
	{
		const AudioSettings& q = settings.audio;
		const struct { const char* t; int id; double v; } s[6] = {{"master", ItMaster, q.master}, {"environment", ItEnvironment, q.environment}, {"feedback", ItFeedback, q.feedback}, {"footsteps", ItFootsteps, q.footsteps}, {"interface", ItInterface, q.ui}, {"music", ItMusic, q.music}};
		for (int i = 0; i < 6; ++i) row.Slider(Tr(L, s[i].t), s[i].id, s[i].v, 0, 1, Fmt("%.0f", s[i].v * 100));
		row.Choice(Tr(L, "mutefocus"), ItMuteFocus, q.muteUnfocused ? on : off);
	}
	else if (tab == 3)
	{
		const AccessSettings& q = settings.access;
		row.Choice(Tr(L, "comfort"), ItComfort, settings.sim.comfort ? on : off);
		row.Choice(Tr(L, "contrast"), ItContrast, q.highContrast ? on : off);
		row.Choice(Tr(L, "reduce"), ItReduce, q.reduceMotion ? on : off);
		row.Choice(Tr(L, "glyphs"), ItGlyphs, q.keyGlyphs ? on : off);
		row.Choice(Tr(L, "hints"), ItHints, q.hints ? on : off);
		row.Choice(Tr(L, "flash"), ItFlash, q.contactFlash ? on : off);
		row.Choice(Tr(L, "trail"), ItTrail, q.mapTrail ? on : off);
		row.Slider(Tr(L, "hudscale"), ItHudScale, q.hudScale, .75, 1.5, Fmt("%.2f", q.hudScale));
	}
	else if (tab == 4)
	{
		row.Choice(Tr(L, "english"), ItEnglish, L == "en" ? "\xE2\x80\xA2" : "");
		row.Choice(Tr(L, "russian"), ItRussian, L == "ru" ? "\xE2\x80\xA2" : "");
	}

	if (tab != 5)
	{
		double y = 346;
		for (size_t i = 0; i < r.size(); ++i)
		{
			Item q = r[i];
			const int index = (int)items.size();
			const bool f = index == focus;
			const double step = q.frac >= 0 ? 66.0 : 52.0;
			const Color4 c = (f ? kTextMain : kTextSecond).Fade(a);
			ui.Text(rx, y, q.label, 23, c);
			ui.Text(rx + rw, y, q.value, 23, c, 2);
			q.x = rx; q.w = rw;
			if (q.frac >= 0)
			{
				ui.Line(Vec2(rx, y + 17), Vec2(rx + rw, y + 17), kTextSecond.Fade(a * 0.34), 1.2);
				ui.Line(Vec2(rx, y + 17), Vec2(rx + rw * q.frac, y + 17), kTextMain.Fade(a * (f ? 1.0 : 0.75)), 2.4);
				if (f) ui.Disc(Vec2(rx + rw * q.frac, y + 17), 4.6, kTextMain.Fade(a));
				q.y = y - 24; q.h = 58;
			}
			else { q.y = y - 30; q.h = 46; }
			if (f && q.frac < 0) ui.Disc(Vec2(rx - 20, y - 7), 3.4, kTextMain.Fade(a));
			items.push_back(q);
			y += step;
		}
	}
	else
	{
		// two columns of keys, scrolled by the wheel or by the focus
		const double top = 300, rowH = 44, view = 620;
		const int first = (int)items.size();
		const int rows = ActCount;
		if (focus >= first && focus < first + rows * 2 && !pointerMoved)
		{
			const double fy = ((focus - first) / 2) * rowH;
			if (fy - d->scroll < 0) d->scroll = fy;
			if (fy - d->scroll > view - rowH) d->scroll = fy - view + rowH;
		}
		d->scroll = ClampT(d->scroll, 0.0, MaxT(0.0, rows * rowH - view));
		ui.Clip(rx - 30, top - 30, rw + 60, view + 8);
		for (int i = 0; i < rows; ++i)
		{
			const double y = top + i * rowH - d->scroll;
			const bool vis = y > top - 34 && y < top + view;
			const std::string label = Tr(L, (std::string("a_") + ActionName(i)).c_str());
			const int idx = (int)items.size();
			const bool f = focus == idx || focus == idx + 1;
			if (vis) ui.Text(rx, y, label, 21, (f ? kTextMain : kTextSecond).Fade(a));
			for (int s = 0; s < 2; ++s)
			{
				Item q;
				q.id = ItBindFirst + i * 2 + s;
				q.x = rx + rw * (s == 0 ? 0.56 : 0.79); q.w = rw * 0.21; q.y = y - 28; q.h = 40;
				q.enabled = true;
				const std::string& k = settings.keys.key[i][s];
				const bool on2 = focus == (int)items.size();
				const bool cap = capture == i && captureSlot == s;
				if (vis)
				{
					ui.Text(q.x + 8, y, cap ? Tr(L, "press") : (k.empty() ? Tr(L, "none") : KeyLabel(k, L).c_str()), 21, (on2 || cap ? kTextMain : kTextSecond).Fade(a));
					if (on2) ui.Line(Vec2(q.x + 8, y + 8), Vec2(q.x + q.w - 12, y + 8), kAccent.Fade(a * 0.9), 1.4);
				}
				else if (y <= top - 34 || y >= top + view) { q.y = -1000; q.h = 0; }
				items.push_back(q);
			}
		}
		ui.Unclip();
		if (rows * rowH > view)
		{
			const double h = view * view / (rows * rowH), y = top - 26 + (view - h) * d->scroll / (rows * rowH - view);
			ui.Line(Vec2(rx + rw + 22, y), Vec2(rx + rw + 22, y + h), kTextSecond.Fade(0.4 * a), 2.0);
		}
	}

	// bottom row
	const bool dirty = tab == 1 && (edited.display.res.w != settings.display.res.w || edited.display.res.h != settings.display.res.h || edited.display.window != settings.display.window || edited.display.vsync != settings.display.vsync ||
		edited.display.fpsLimit != settings.display.fpsLimit || edited.display.quality != settings.display.quality || edited.display.resScale != settings.display.resScale);
	struct Btn { const char* t; int id; double x; int align; };
	const Btn b[3] = {{"back", ItBack, rx, 0}, {"reset", ItDefaults, rx + rw * 0.5, 1}, {"apply", ItApply, rx + rw, 2}};
	for (int i = 0; i < 3; ++i)
	{
		if (b[i].id == ItApply && !dirty) continue;
		if (b[i].id == ItDefaults && (tab == 4)) continue;
		Item q;
		q.label = Tr(L, b[i].t);
		q.id = b[i].id;
		const double w = host.TextWidth(q.label, 23, 400);
		q.x = b[i].x - (b[i].align == 0 ? 10 : (b[i].align == 1 ? w * 0.5 + 10 : w + 10)); q.w = w + 20; q.y = 968; q.h = 48;
		const bool f = (int)items.size() == focus;
		ui.Text(b[i].x, 1000, q.label, 23, (f ? kTextMain : kTextSecond).Fade(a), b[i].align);
		if (f) ui.Line(Vec2(q.x + 10, 1010), Vec2(q.x + q.w - 10, 1010), kAccent.Fade(a * 0.9), 1.4);
		items.push_back(q);
	}
}

void App::Back()
{
	AudioShot s;
	s.sound = "UI_Back";
	s.gain = settings.audio.ui * settings.audio.master;
	switch (screen)
	{
	case ScrPlay:
		if (d->pending != PendNone || d->waitSlice) return;
		screen = ScrPause; focus = 0; transition = 0; held.clear(); pressed.clear();
		return;
	case ScrEpilogue:
		if (d->pending != PendNone || epi.ending) return;
		screen = ScrPause; focus = 0; transition = 0; held.clear(); pressed.clear();
		return;
	case ScrMap: screen = ScrPlay; transition = 0; break;
	case ScrPause: screen = d->outside ? ScrEpilogue : ScrPlay; transition = 0; held.clear(); pressed.clear(); break;
	case ScrSettings:
		if (tab == 5) { tab = 0; focus = 5 + 6; transition = 0; break; }
		SaveSettings();
		screen = returnTo;
		focus = lastFocus;
		transition = 0;
		break;
	case ScrConfirm:
		if (confirm == AskDataFailed || confirm == AskLoadNotice || confirm == AskSaveFailed) { Activate(confirm == AskDataFailed ? ItYes : ItNo); return; }
		screen = returnTo; focus = lastFocus; confirm = AskNone; transition = 0;
		break;
	default: return; // the title is left only by an explicit choice
	}
	d->queue.push_back(s);
}

void App::Activate(int id)
{
	if (d->pending != PendNone) return;
	AudioShot snd;
	snd.sound = "UI_Confirm";
	snd.gain = settings.audio.ui * settings.audio.master;
	d->queue.push_back(snd);
	switch (id)
	{
	case ItContinue: BeginContinue(); return;
	case ItNew:
		if (haveSave) { confirm = AskNew; returnTo = screen; lastFocus = focus; screen = ScrConfirm; focus = 0; transition = 0; }
		else BeginNew();
		return;
	case ItSettings: edited = settings; returnTo = screen; lastFocus = focus; screen = ScrSettings; tab = 0; focus = 5; transition = 0; return;
	case ItQuit: SaveSettings(); host.Quit(); return;
	case ItResume: screen = d->outside ? ScrEpilogue : ScrPlay; transition = 0; held.clear(); pressed.clear(); return;
	case ItRestart: confirm = AskRestart; returnTo = screen; lastFocus = focus; screen = ScrConfirm; focus = 0; transition = 0; return;
	case ItTitle: confirm = AskTitle; returnTo = screen; lastFocus = focus; screen = ScrConfirm; focus = 0; transition = 0; return;
	case ItTabControls: case ItTabDisplay: case ItTabAudio: case ItTabAccess: case ItTabLanguage:
		tab = id - ItTabControls;
		edited = settings;
		return;
	case ItBindings: tab = 5; focus = 5; d->scroll = 0; transition = 0; return;
	case ItBack: Back(); return;
	case ItApply:
		settings.display = edited.display;
		settings.display.brightness = MaxT(.6, settings.display.brightness);
		host.ApplyDisplay(settings.display);
		SaveSettings();
		return;
	case ItDefaults:
	{
		const Settings def;
		if (tab == 0) { settings.sim = def.sim; }
		else if (tab == 1) { const Resolution q = settings.display.res; edited.display = def.display; edited.display.res = q; settings.display.brightness = def.display.brightness; settings.display.hfov = def.display.hfov; }
		else if (tab == 2) settings.audio = def.audio;
		else if (tab == 3) { settings.access = def.access; settings.sim.comfort = false; }
		else if (tab == 5) settings.keys.Defaults();
		sim.settings = settings.sim;
		return;
	}
	case ItEnglish: settings.language = "en"; SaveSettings(); return;
	case ItRussian: settings.language = "ru"; SaveSettings(); return;
	case ItNo:
		if (confirm == AskDataFailed) { host.Quit(); return; }
		d->notice.clear();
		screen = returnTo; focus = lastFocus; confirm = AskNone; transition = 0;
		return;
	case ItYes:
	{
		const int q = confirm;
		confirm = AskNone;
		transition = 0;
		if (q == AskNew) { screen = ScrTitle; BeginNew(); }
		else if (q == AskRestart)
		{
			screen = ScrPlay;
			wanted = -1;
			d->pending = PendRestart;
			d->Cover(1, 0.5, Color4(0, 0, 0, 1));
		}
		else if (q == AskTitle) { screen = ScrPause; BackToTitle(); }
		else if (q == AskSaveFailed) { d->notice = WriteSave() ? std::string() : std::string("q_savefail"); screen = returnTo; }
		else if (q == AskLoadNotice) { d->notice.clear(); screen = returnTo; }
		else if (q == AskDataFailed) { d->notice.clear(); d->loadError = false; screen = returnTo; }
		return;
	}
	default: break;
	}
	if (id >= ItBindFirst) { capture = (id - ItBindFirst) / 2; captureSlot = (id - ItBindFirst) % 2; return; }
	Adjust(id, 1);
}

// dir: -1 / +1 steps, 1000 + f sets the fraction of a slider.
void App::Adjust(int id, double dir)
{
	const bool abs = dir >= 999.0;
	const double f = dir - 1000.0;
	struct S
	{
		static void Set(double& v, double lo, double hi, double step, bool isAbs, double frac, double way)
		{
			const double n = isAbs ? lo + (hi - lo) * frac : v + step * way;
			v = ClampT(std::floor(n / step + 0.5) * step, lo, hi);
		}
	};
	DisplaySettings& e = edited.display;
	switch (id)
	{
	case ItMouse: S::Set(settings.sim.mouseSensitivity, .02, .40, .01, abs, f, dir); break;
	case ItObjMouse: S::Set(settings.sim.objectMouse, .02, .40, .01, abs, f, dir); break;
	case ItRotSpeed: S::Set(settings.sim.rotationDegS, 20, 90, 5, abs, f, dir); break;
	case ItObjSpeed: S::Set(settings.sim.objectDegS, 20, 90, 5, abs, f, dir); break;
	case ItRotMode: settings.sim.snap = !settings.sim.snap; break;
	case ItInvert: settings.sim.invertY = !settings.sim.invertY; break;
	case ItResolution:
	{
		const std::vector<Resolution> r = host.Resolutions();
		if (r.empty()) break;
		int at = 0;
		double best = 1e30;
		for (size_t i = 0; i < r.size(); ++i) { const double q = std::fabs((double)r[i].w - e.res.w) + std::fabs((double)r[i].h - e.res.h); if (q < best) { best = q; at = (int)i; } }
		at = (at + (dir < 0 ? (int)r.size() - 1 : 1)) % (int)r.size();
		e.res = r[at];
		break;
	}
	case ItWindow: e.window = (e.window + (dir < 0 ? 2 : 1)) % 3; break;
	case ItVsync: e.vsync = !e.vsync; break;
	case ItFps:
	{
		static const int o[7] = {30, 60, 75, 90, 120, 144, 0};
		int at = 1;
		for (int i = 0; i < 7; ++i) if (o[i] == e.fpsLimit) at = i;
		e.fpsLimit = o[(at + (dir < 0 ? 6 : 1)) % 7];
		break;
	}
	case ItQuality: e.quality = (e.quality + (dir < 0 ? 2 : 1)) % 3; break;
	case ItScale: { double v = e.resScale; S::Set(v, 50, 100, 5, abs, f, dir); e.resScale = (int)v; break; }
	case ItBrightness: S::Set(settings.display.brightness, .6, 1.5, .05, abs, f, dir); edited.display.brightness = settings.display.brightness; break;
	case ItFov: S::Set(settings.display.hfov, 75, 110, 1, abs, f, dir); edited.display.hfov = settings.display.hfov; break;
	case ItMaster: S::Set(settings.audio.master, 0, 1, .05, abs, f, dir); break;
	case ItEnvironment: S::Set(settings.audio.environment, 0, 1, .05, abs, f, dir); break;
	case ItFeedback: S::Set(settings.audio.feedback, 0, 1, .05, abs, f, dir); break;
	case ItFootsteps: S::Set(settings.audio.footsteps, 0, 1, .05, abs, f, dir); break;
	case ItInterface: S::Set(settings.audio.ui, 0, 1, .05, abs, f, dir); break;
	case ItMusic: S::Set(settings.audio.music, 0, 1, .05, abs, f, dir); break;
	case ItMuteFocus: settings.audio.muteUnfocused = !settings.audio.muteUnfocused; break;
	case ItComfort: settings.sim.comfort = !settings.sim.comfort; break;
	case ItContrast: settings.access.highContrast = !settings.access.highContrast; break;
	case ItReduce: settings.access.reduceMotion = !settings.access.reduceMotion; break;
	case ItGlyphs: settings.access.keyGlyphs = !settings.access.keyGlyphs; break;
	case ItHints: settings.access.hints = !settings.access.hints; break;
	case ItFlash: settings.access.contactFlash = !settings.access.contactFlash; break;
	case ItTrail: settings.access.mapTrail = !settings.access.mapTrail; break;
	case ItHudScale: S::Set(settings.access.hudScale, .75, 1.5, .05, abs, f, dir); break;
	default: return;
	}
	sim.settings = settings.sim;
}

} // namespace to4
