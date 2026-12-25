#include "TO4View.h"

namespace to4
{

void Bindings::Defaults()
{
	for (int i = 0; i < ActCount; ++i) key[i][0] = key[i][1] = std::string();
	static const char* d[ActCount] = {
		"W", "S", "D", "A", "E", "Q", "SpaceBar", "LeftShift",
		"R", "F", "Z", "X", "T", "G", "C", "V",
		"R", "F", "Z", "X", "T", "G", "C", "V",
		"LeftControl", "LeftAlt", "LeftMouseButton", "RightMouseButton", "BackSpace", "B", "H"};
	for (int i = 0; i < ActCount; ++i) key[i][0] = d[i];
	key[ActSlow][1] = "RightControl";
	key[ActFine][1] = "RightAlt";
	key[ActMoveFPos][1] = "Up";
	key[ActMoveFNeg][1] = "Down";
	key[ActMoveRPos][1] = "Right";
	key[ActMoveRNeg][1] = "Left";
}

// 1 navigation, 2 object, 3 both
static int Context(int a)
{
	if (a >= ActObjZWPos && a <= ActObjXYNeg) return 2;
	if (a >= ActFine) return 3;
	return 1;
}

int Bindings::Conflict(int action, const std::string& k) const
{
	if (k.empty()) return -1;
	for (int i = 0; i < ActCount; ++i)
		if (i != action && (Context(i) & Context(action)) && (key[i][0] == k || key[i][1] == k)) return i;
	return -1;
}

Settings::Settings() : language("en") { keys.Defaults(); }

static double N(const JsonValue& j, const char* k, double def, double lo, double hi)
{
	const double v = j.Get(k).Num(def);
	return std::isfinite(v) ? ClampT(v, lo, hi) : def;
}
static JsonValue Num(double v) { return JsonValue::MakeNumber(v); }
static JsonValue Flag(bool v) { return JsonValue::MakeBool(v); }

std::string Settings::Encode() const
{
	JsonValue j = JsonValue::MakeObject();
	j.Set("schema", Num(1));
	j.Set("controls_revision", JsonValue::MakeString("0.5"));
	j.Set("language", JsonValue::MakeString(language));
	JsonValue v = JsonValue::MakeObject();
	v.Set("width", Num(display.res.w)); v.Set("height", Num(display.res.h)); v.Set("window", Num(display.window));
	v.Set("vsync", Flag(display.vsync)); v.Set("fps", Num(display.fpsLimit)); v.Set("quality", Num(display.quality));
	v.Set("scale", Num(display.resScale)); v.Set("brightness", Num(display.brightness)); v.Set("hfov", Num(display.hfov));
	j.Set("display", v);
	JsonValue a = JsonValue::MakeObject();
	a.Set("master", Num(audio.master)); a.Set("environment", Num(audio.environment)); a.Set("feedback", Num(audio.feedback));
	a.Set("footsteps", Num(audio.footsteps)); a.Set("ui", Num(audio.ui)); a.Set("music", Num(audio.music)); a.Set("muteUnfocused", Flag(audio.muteUnfocused));
	j.Set("audio", a);
	JsonValue c = JsonValue::MakeObject();
	c.Set("highContrast", Flag(access.highContrast)); c.Set("reduceMotion", Flag(access.reduceMotion)); c.Set("keyGlyphs", Flag(access.keyGlyphs));
	c.Set("hints", Flag(access.hints)); c.Set("contactFlash", Flag(access.contactFlash)); c.Set("mapTrail", Flag(access.mapTrail)); c.Set("hudScale", Num(access.hudScale));
	j.Set("accessibility", c);
	JsonValue s = JsonValue::MakeObject();
	s.Set("mouse", Num(sim.mouseSensitivity)); s.Set("objectMouse", Num(sim.objectMouse)); s.Set("invertY", Flag(sim.invertY));
	s.Set("rotation", Num(sim.rotationDegS)); s.Set("object", Num(sim.objectDegS)); s.Set("comfort", Flag(sim.comfort)); s.Set("snap", Flag(sim.snap));
	j.Set("controls", s);
	JsonValue k = JsonValue::MakeObject();
	for (int i = 0; i < ActCount; ++i)
	{
		JsonValue p = JsonValue::MakeArray();
		p.Push(JsonValue::MakeString(keys.key[i][0]));
		p.Push(JsonValue::MakeString(keys.key[i][1]));
		k.Set(ActionName(i), p);
	}
	j.Set("bindings", k);
	return j.Write();
}

bool Settings::Decode(const std::string& text)
{
	JsonValue j;
	std::string err;
	if (!JsonValue::Parse(text.data(), text.size(), j, err) || j.Get("schema").Int() != 1) return false;
	Settings d;
	language = j.Get("language").Str("en") == "ru" ? "ru" : "en";
	const JsonValue& v = j.Get("display");
	display.res.w = (int)N(v, "width", d.display.res.w, 640, 16384);
	display.res.h = (int)N(v, "height", d.display.res.h, 360, 16384);
	display.window = (int)N(v, "window", 1, 0, 2);
	display.vsync = v.Get("vsync").Flag(true);
	display.fpsLimit = (int)N(v, "fps", 60, 0, 360);
	display.quality = (int)N(v, "quality", 1, 0, 2);
	display.resScale = (int)N(v, "scale", 100, 50, 100);
	display.brightness = N(v, "brightness", 1.0, 0.6, 1.5);
	display.hfov = N(v, "hfov", 90, 75, 110);
	const JsonValue& a = j.Get("audio");
	audio.master = N(a, "master", .75, 0, 1); audio.environment = N(a, "environment", .65, 0, 1); audio.feedback = N(a, "feedback", .8, 0, 1);
	audio.footsteps = N(a, "footsteps", .8, 0, 1); audio.ui = N(a, "ui", .7, 0, 1); audio.music = N(a, "music", .8, 0, 1); audio.muteUnfocused = a.Get("muteUnfocused").Flag(true);
	const JsonValue& c = j.Get("accessibility");
	access.highContrast = c.Get("highContrast").Flag(false); access.reduceMotion = c.Get("reduceMotion").Flag(false); access.keyGlyphs = c.Get("keyGlyphs").Flag(false);
	access.hints = c.Get("hints").Flag(true); access.contactFlash = c.Get("contactFlash").Flag(true); access.mapTrail = c.Get("mapTrail").Flag(false);
	access.hudScale = N(c, "hudScale", 1.0, .75, 1.5);
	const JsonValue& s = j.Get("controls");
	sim.mouseSensitivity = N(s, "mouse", .12, .02, .5); sim.objectMouse = N(s, "objectMouse", .12, .02, .5); sim.invertY = s.Get("invertY").Flag(false);
	sim.rotationDegS = N(s, "rotation", 55, 20, 90); sim.objectDegS = N(s, "object", 45, 20, 90); sim.comfort = s.Get("comfort").Flag(false); sim.snap = s.Get("snap").Flag(false);
	const JsonValue& k = j.Get("bindings");
	keys.Defaults();
	for (int i = 0; i < ActCount; ++i)
	{
		const JsonValue& p = k.Get(ActionName(i));
		if (p.Size() == 2 && p.At(0).kind == JsonValue::String && p.At(1).kind == JsonValue::String)
		{
			keys.key[i][0] = p.At(0).str;
			keys.key[i][1] = p.At(1).str;
		}
	}
	// A mandatory command is never left without a key.
	Bindings def;
	def.Defaults();
	for (int i = 0; i < ActCount; ++i) if (keys.key[i][0].empty() && keys.key[i][1].empty()) keys.key[i][0] = def.key[i][0];
	return true;
}

// ---------------------------------------------------------------------------

namespace
{
struct Entry { const char* id; const char* en; const char* ru; };
const Entry kText[] = {
	{"title", "THE OBJECT", "THE OBJECT"},
	{"continue", "continue", "продолжить"},
	{"new", "new game", "новая игра"},
	{"settings", "settings", "настройки"},
	{"quit", "quit", "выход"},
	{"resume", "resume", "вернуться"},
	{"restart", "restart section", "начать раздел заново"},
	{"totitle", "return to title", "в главное меню"},
	{"orientation", "orientation", "ориентация"},
	{"mapkeys", "tab / esc", "tab / esc"},
	{"controls", "controls", "управление"},
	{"display", "display", "изображение"},
	{"audio", "audio", "звук"},
	{"access", "accessibility", "доступность"},
	{"language", "language", "язык"},
	{"back", "back", "назад"},
	{"apply", "apply", "применить"},
	{"reset", "restore defaults", "по умолчанию"},
	{"mouse", "mouse sensitivity", "чувствительность мыши"},
	{"objmouse", "object sensitivity", "чувствительность объекта"},
	{"invert", "invert vertical look", "инверсия по вертикали"},
	{"rotspeed", "4D rotation speed", "скорость 4D-вращения"},
	{"objspeed", "object rotation speed", "скорость вращения объекта"},
	{"rotmode", "rotation mode", "режим вращения"},
	{"continuous", "continuous", "плавно"},
	{"steps", "steps of 15\xC2\xB0", "шаг 15\xC2\xB0"},
	{"bindings", "key bindings", "назначение клавиш"},
	{"resolution", "resolution", "разрешение"},
	{"window", "window mode", "режим окна"},
	{"fullscreen", "fullscreen", "полный экран"},
	{"borderless", "borderless", "без рамки"},
	{"windowed", "window", "окно"},
	{"vsync", "vertical sync", "верт. синхронизация"},
	{"fps", "frame rate limit", "ограничение кадров"},
	{"unlimited", "unlimited", "нет"},
	{"quality", "quality", "качество"},
	{"low", "low", "низкое"},
	{"medium", "medium", "среднее"},
	{"high", "high", "высокое"},
	{"scale", "resolution scale", "масштаб рендера"},
	{"brightness", "brightness", "яркость"},
	{"fov", "field of view", "поле зрения"},
	{"master", "master", "общая громкость"},
	{"environment", "environment", "окружение"},
	{"feedback", "feedback", "отклик"},
	{"footsteps", "footsteps", "шаги"},
	{"interface", "interface", "интерфейс"},
	{"music", "music", "музыка"},
	{"mutefocus", "mute in background", "без звука в фоне"},
	{"comfort", "slow 4D rotation", "медленное 4D-вращение"},
	{"contrast", "high contrast", "высокий контраст"},
	{"reduce", "reduce motion", "меньше движения"},
	{"glyphs", "always show keys", "всегда показывать клавиши"},
	{"hints", "hints", "подсказки"},
	{"flash", "contact flash", "вспышка касания"},
	{"trail", "trail on the map", "след на карте"},
	{"hudscale", "interface scale", "масштаб интерфейса"},
	{"on", "on", "вкл"},
	{"off", "off", "выкл"},
	{"english", "English", "English"},
	{"russian", "\xD0\xA0\xD1\x83\xD1\x81\xD1\x81\xD0\xBA\xD0\xB8\xD0\xB9", "\xD0\xA0\xD1\x83\xD1\x81\xD1\x81\xD0\xBA\xD0\xB8\xD0\xB9"},
	{"q_new", "replace the saved game?", "заменить сохранённую игру?"},
	{"q_restart", "restart this section?", "начать раздел заново?"},
	{"q_title", "return to title?", "выйти в главное меню?"},
	{"q_title2", "progress since the last safe point is not kept", "путь после последней точки не сохранится"},
	{"q_savefail", "the game could not be saved", "не удалось сохранить игру"},
	{"q_updated", "the game was updated and this section has changed, it starts again", "игра обновилась, этот раздел изменился и начнётся сначала"},
	{"q_loadfail", "the saved place is not available, the section starts again", "место сохранения недоступно, раздел начнётся сначала"},
	{"q_datafail", "game data could not be read", "не удалось прочитать данные игры"},
	{"retry", "retry", "повторить"},
	{"cancel", "cancel", "отмена"},
	{"confirm", "confirm", "подтвердить"},
	{"ok", "ok", "хорошо"},
	{"press", "press a key", "нажмите клавишу"},
	{"none", "\xE2\x80\x94", "\xE2\x80\x94"},
	{"a_move_f_pos", "forward", "вперёд"},
	{"a_move_f_neg", "back", "назад"},
	{"a_move_r_pos", "right", "вправо"},
	{"a_move_r_neg", "left", "влево"},
	{"a_move_n_pos", "hidden axis +", "скрытая ось +"},
	{"a_move_n_neg", "hidden axis \xE2\x88\x92", "скрытая ось \xE2\x88\x92"},
	{"a_move_u_pos", "up (last section)", "вверх (последний раздел)"},
	{"a_move_u_neg", "down (last section)", "вниз (последний раздел)"},
	{"a_rotate_fn_pos", "tilt forward / hidden +", "наклон вперёд / скрытая +"},
	{"a_rotate_fn_neg", "tilt forward / hidden \xE2\x88\x92", "наклон вперёд / скрытая \xE2\x88\x92"},
	{"a_rotate_rn_pos", "tilt right / hidden +", "наклон вправо / скрытая +"},
	{"a_rotate_rn_neg", "tilt right / hidden \xE2\x88\x92", "наклон вправо / скрытая \xE2\x88\x92"},
	{"a_rotate_un_pos", "tilt up / hidden +", "наклон вверх / скрытая +"},
	{"a_rotate_un_neg", "tilt up / hidden \xE2\x88\x92", "наклон вверх / скрытая \xE2\x88\x92"},
	{"a_rotate_ru_pos", "roll +", "крен +"},
	{"a_rotate_ru_neg", "roll \xE2\x88\x92", "крен \xE2\x88\x92"},
	{"a_object_zw_pos", "object Z / W +", "объект Z / W +"},
	{"a_object_zw_neg", "object Z / W \xE2\x88\x92", "объект Z / W \xE2\x88\x92"},
	{"a_object_xw_pos", "object X / W +", "объект X / W +"},
	{"a_object_xw_neg", "object X / W \xE2\x88\x92", "объект X / W \xE2\x88\x92"},
	{"a_object_yw_pos", "object Y / W +", "объект Y / W +"},
	{"a_object_yw_neg", "object Y / W \xE2\x88\x92", "объект Y / W \xE2\x88\x92"},
	{"a_object_xy_pos", "object X / Y +", "объект X / Y +"},
	{"a_object_xy_neg", "object X / Y \xE2\x88\x92", "объект X / Y \xE2\x88\x92"},
	{"a_slow", "walk slowly", "медленный шаг"},
	{"a_fine", "fine rotation", "точное вращение"},
	{"a_interact", "interact", "взаимодействие"},
	{"a_cancel", "release", "отпустить"},
	{"a_reset", "hold: last safe point", "удерживать: последняя точка"},
	{"a_straighten", "level the tilt", "выровнять наклон"},
	{"a_hint", "hint", "подсказка"},
	{"map", "map", "карта"},
	{"walk", "walk", "ходьба"},
	{"look", "look", "обзор"},
	{"a_shift", "hidden axis", "скрытая ось"},
	{"a_updown", "up / down", "вверх / вниз"},
	{"a_tilt_fn", "tilt forward", "наклон вперёд"},
	{"a_tilt_rn", "tilt sideways", "наклон вбок"},
	{"a_tilt_un", "tilt upwards", "наклон вверх"},
	{"a_roll", "roll", "крен"},
};
struct Label { const char* key; const char* en; const char* ru; };
const Label kKeys[] = {
	{"SpaceBar", "Space", "Пробел"}, {"LeftShift", "Shift", "Shift"}, {"RightShift", "Right Shift", "Правый Shift"}, {"LeftControl", "Ctrl", "Ctrl"}, {"RightControl", "Right Ctrl", "Правый Ctrl"},
	{"LeftAlt", "Alt", "Alt"}, {"RightAlt", "Right Alt", "Правый Alt"}, {"LeftCommand", "Cmd", "Cmd"}, {"RightCommand", "Right Cmd", "Правый Cmd"},
	{"LeftMouseButton", "LMB", "ЛКМ"}, {"RightMouseButton", "RMB", "ПКМ"}, {"MiddleMouseButton", "MMB", "СКМ"}, {"ThumbMouseButton", "Mouse 4", "Мышь 4"}, {"ThumbMouseButton2", "Mouse 5", "Мышь 5"},
	{"BackSpace", "Backspace", "Backspace"}, {"Enter", "Enter", "Enter"}, {"Up", "Up", "Вверх"}, {"Down", "Down", "Вниз"}, {"Left", "Left", "Влево"}, {"Right", "Right", "Вправо"},
	{"One", "1", "1"}, {"Two", "2", "2"}, {"Three", "3", "3"}, {"Four", "4", "4"}, {"Five", "5", "5"}, {"Six", "6", "6"}, {"Seven", "7", "7"}, {"Eight", "8", "8"}, {"Nine", "9", "9"}, {"Zero", "0", "0"},
	{"LeftBracket", "[", "["}, {"RightBracket", "]", "]"}, {"Semicolon", ";", ";"}, {"Apostrophe", "'", "'"}, {"Comma", ",", ","}, {"Period", ".", "."}, {"Slash", "/", "/"}, {"Backslash", "\\", "\\"}, {"Hyphen", "-", "-"}, {"Equals", "=", "="}, {"Tilde", "`", "`"},
};
} // namespace

const char* Tr(const std::string& language, const char* id)
{
	const bool ru = language == "ru";
	for (size_t i = 0; i < sizeof(kText) / sizeof(kText[0]); ++i)
		if (std::strcmp(kText[i].id, id) == 0) return ru ? kText[i].ru : kText[i].en;
	return id;
}

std::string KeyLabel(const std::string& key, const std::string& language)
{
	const bool ru = language == "ru";
	for (size_t i = 0; i < sizeof(kKeys) / sizeof(kKeys[0]); ++i)
		if (key == kKeys[i].key) return ru ? kKeys[i].ru : kKeys[i].en;
	return key;
}

} // namespace to4
