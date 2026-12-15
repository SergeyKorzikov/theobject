// Save schema 3: canonical committed snapshot of the latest safe checkpoint.
#include "TO4Sim.h"

namespace to4
{

void SaveCodec::Capture(const Sim& sim, SaveData& d)
{
	const Manifest& m = sim.world->m;
	d.schema = 3;
	d.level = m.id;
	d.manifestHash = m.sourceHash;
	d.convention = m.free4 ? "sphere_center" : "feet";
	d.checkpoint = sim.s.checkpoint;
	d.p = sim.s.checkpointP;
	d.b = sim.s.checkpointB;
	d.keys = sim.saved.keys;
	d.gateBits = sim.saved.gateBits;
	d.frameDone = sim.saved.frameDone;
	d.discovered = sim.saved.discovered;
	d.compassProgress = sim.saved.compassProgress;
	d.gateIds.clear(); d.frameIds.clear(); d.compassIds.clear(); d.keyIds.clear();
	for (size_t i = 0; i < m.gates.size(); ++i) d.gateIds.push_back(m.gates[i].id);
	for (size_t i = 0; i < m.frames.size(); ++i) d.frameIds.push_back(m.frames[i].id);
	for (size_t i = 0; i < m.compasses.size(); ++i) d.compassIds.push_back(m.compasses[i].id);
	for (size_t i = 0; i < m.keys.size(); ++i) d.keyIds.push_back(m.keys[i].id);
}

static bool SameIds(const std::vector<std::string>& a, const std::vector<std::string>& b)
{
	if (a.size() != b.size()) return false;
	for (size_t i = 0; i < a.size(); ++i) if (a[i] != b[i]) return false;
	return true;
}

bool SaveCodec::Apply(const SaveData& d, Sim& sim, std::string& why)
{
	const Manifest& m = sim.world->m;
	if (d.schema != 3) { why = "schema"; return false; }
	if (d.level != m.id) { why = "level"; return false; }
	if (d.manifestHash != m.sourceHash) { why = "manifest"; return false; }
	if (d.convention != (m.free4 ? "sphere_center" : "feet")) { why = "convention"; return false; }
	std::vector<std::string> g, f, c, k;
	for (size_t i = 0; i < m.gates.size(); ++i) g.push_back(m.gates[i].id);
	for (size_t i = 0; i < m.frames.size(); ++i) f.push_back(m.frames[i].id);
	for (size_t i = 0; i < m.compasses.size(); ++i) c.push_back(m.compasses[i].id);
	for (size_t i = 0; i < m.keys.size(); ++i) k.push_back(m.keys[i].id);
	if (!SameIds(g, d.gateIds) || !SameIds(f, d.frameIds) || !SameIds(c, d.compassIds) || !SameIds(k, d.keyIds)) { why = "ids"; return false; }
	if (d.gateBits.size() != g.size() || d.frameDone.size() != f.size() || d.compassProgress.size() != c.size() || d.keys.size() != k.size() || d.discovered.size() != m.groups.size()) { why = "sizes"; return false; }
	if (!d.p.Finite() || !d.b.Finite()) { why = "not finite"; return false; }
	if (d.b.OrthoError() > 1e-4 || d.b.Det() < 0.5) { why = "orientation"; return false; }
	if (!m.free4 && std::fabs(d.b.c[BU].v[1] - 1.0) > 1e-4) { why = "gravity basis"; return false; }
	for (size_t i = 0; i < d.keys.size(); ++i)
		if (!d.keys[i].o.Finite() || d.keys[i].o.OrthoError() > 1e-4 || d.keys[i].o.Det() < 0.5) { why = "key orientation"; return false; }
	if (d.checkpoint < 0 || d.checkpoint > MaxT(0, (int)m.checkpoints.size() - 1)) { why = "checkpoint"; return false; }
	// Solved stations and gate bits have to agree: nothing opens from old progress.
	for (size_t i = 0; i < m.frames.size(); ++i) if ((d.frameDone[i] != 0) != (d.gateBits[m.frames[i].gate] != 0)) { why = "frame gate"; return false; }
	for (size_t i = 0; i < m.keys.size(); ++i) if (d.keys[i].inserted != (d.gateBits[m.keys[i].gate] != 0)) { why = "key gate"; return false; }
	for (size_t i = 0; i < m.compasses.size(); ++i)
	{
		const int n = (int)m.compasses[i].targets.size();
		if (d.compassProgress[i] < 0 || d.compassProgress[i] > n || (d.compassProgress[i] == n) != (d.gateBits[m.compasses[i].gate] != 0)) { why = "compass gate"; return false; }
	}
	std::vector<Vec4> go(m.gates.size());
	for (size_t i = 0; i < go.size(); ++i) if (d.gateBits[i]) go[i] = m.gates[i].open;
	if (!sim.Collision().Inside(d.p, go, 1e-3)) { why = "position"; return false; }

	sim.s.checkpoint = d.checkpoint;
	sim.s.checkpointP = d.p;
	sim.s.checkpointB = d.b;
	if (m.free4) Orthonormalize(sim.s.checkpointB); else OrthonormalizeGravity(sim.s.checkpointB);
	sim.saved.keys = d.keys;
	sim.saved.gateBits = d.gateBits;
	sim.saved.frameDone = d.frameDone;
	sim.saved.discovered = d.discovered;
	sim.saved.compassProgress = d.compassProgress;
	sim.RestoreCheckpoint();
	return true;
}

static JsonValue MatJson(const Mat4& b)
{
	JsonValue a = JsonValue::MakeArray();
	for (int i = 0; i < 4; ++i) for (int k = 0; k < 4; ++k) a.Push(JsonValue::MakeNumber(b.c[i].v[k]));
	return a;
}
static bool JsonMat(const JsonValue& j, Mat4& b)
{
	if (j.Size() != 16) return false;
	for (int i = 0; i < 16; ++i)
	{
		if (j.At(i).kind != JsonValue::Number) return false;
		b.c[i / 4].v[i % 4] = j.At(i).num;
	}
	return true;
}
static JsonValue StrJson(const std::vector<std::string>& v)
{
	JsonValue a = JsonValue::MakeArray();
	for (size_t i = 0; i < v.size(); ++i) a.Push(JsonValue::MakeString(v[i]));
	return a;
}
static std::vector<std::string> JsonStr(const JsonValue& j)
{
	std::vector<std::string> v;
	for (size_t i = 0; i < j.Size(); ++i) v.push_back(j.At(i).Str());
	return v;
}

std::string SaveCodec::Encode(const SaveData& d)
{
	JsonValue j = JsonValue::MakeObject();
	j.Set("schema", JsonValue::MakeNumber(d.schema));
	j.Set("build", JsonValue::MakeString(d.build));
	j.Set("level", JsonValue::MakeString(d.level));
	j.Set("manifest", JsonValue::MakeString(d.manifestHash));
	j.Set("convention", JsonValue::MakeString(d.convention));
	j.Set("checkpoint", JsonValue::MakeNumber(d.checkpoint));
	j.SetVec("p", d.p.v, 4);
	j.Set("basis", MatJson(d.b));
	JsonValue ks = JsonValue::MakeArray();
	for (size_t i = 0; i < d.keys.size(); ++i)
	{
		JsonValue k = JsonValue::MakeObject();
		k.Set("o", MatJson(d.keys[i].o));
		k.Set("inserted", JsonValue::MakeBool(d.keys[i].inserted));
		ks.Push(k);
	}
	j.Set("keys", ks);
	JsonValue a = JsonValue::MakeArray(), b = a, c = a, e = a;
	for (size_t i = 0; i < d.gateBits.size(); ++i) a.Push(JsonValue::MakeNumber(d.gateBits[i]));
	for (size_t i = 0; i < d.frameDone.size(); ++i) b.Push(JsonValue::MakeNumber(d.frameDone[i]));
	for (size_t i = 0; i < d.compassProgress.size(); ++i) c.Push(JsonValue::MakeNumber(d.compassProgress[i]));
	for (size_t i = 0; i < d.discovered.size(); ++i) e.Push(JsonValue::MakeNumber(d.discovered[i]));
	j.Set("gates", a);
	j.Set("frames", b);
	j.Set("compass", c);
	j.Set("discovered", e);
	j.Set("gateIds", StrJson(d.gateIds));
	j.Set("frameIds", StrJson(d.frameIds));
	j.Set("compassIds", StrJson(d.compassIds));
	j.Set("keyIds", StrJson(d.keyIds));
	j.Set("transaction", JsonValue::MakeNumber(d.gateTransaction));
	j.Set("completed", StrJson(d.completed));
	j.Set("finale", JsonValue::MakeBool(d.finale));
	j.Set("epilogue", JsonValue::MakeBool(d.epiloguePending));
	const std::string bodyText = j.Write();
	JsonValue file = JsonValue::MakeObject();
	file.Set("checksum", JsonValue::MakeString(HashHex(HashBytes(bodyText.data(), bodyText.size()))));
	file.Set("data", JsonValue::MakeString(bodyText));
	return file.Write();
}

bool SaveCodec::Decode(const std::string& text, SaveData& d, std::string& why)
{
	JsonValue file, j;
	if (!JsonValue::Parse(text.data(), text.size(), file, why)) return false;
	const std::string bodyText = file.Get("data").Str();
	if (bodyText.empty() || file.Get("checksum").Str() != HashHex(HashBytes(bodyText.data(), bodyText.size()))) { why = "checksum"; return false; }
	if (!JsonValue::Parse(bodyText.data(), bodyText.size(), j, why)) return false;
	d = SaveData();
	d.schema = j.Get("schema").Int(0);
	d.build = j.Get("build").Str();
	d.level = j.Get("level").Str();
	d.completed = JsonStr(j.Get("completed"));
	d.finale = j.Get("finale").Flag();
	d.epiloguePending = j.Get("epilogue").Flag();
	if (d.schema != 3) { why = "schema"; return false; }
	d.manifestHash = j.Get("manifest").Str();
	d.convention = j.Get("convention").Str();
	d.checkpoint = j.Get("checkpoint").Int(-1);
	if (j.Get("p").Size() != 4) { why = "position"; return false; }
	d.p = j.Get("p").V4();
	if (!JsonMat(j.Get("basis"), d.b)) { why = "basis"; return false; }
	for (size_t i = 0; i < j.Get("keys").Size(); ++i)
	{
		KeyState k;
		if (!JsonMat(j.Get("keys").At(i).Get("o"), k.o)) { why = "key"; return false; }
		k.inserted = j.Get("keys").At(i).Get("inserted").Flag();
		k.slide = k.inserted ? 1.0 : 0.0;
		d.keys.push_back(k);
	}
	for (size_t i = 0; i < j.Get("gates").Size(); ++i) d.gateBits.push_back((uint8_t)(j.Get("gates").At(i).Int() != 0));
	for (size_t i = 0; i < j.Get("frames").Size(); ++i) d.frameDone.push_back((uint8_t)(j.Get("frames").At(i).Int() != 0));
	for (size_t i = 0; i < j.Get("compass").Size(); ++i) d.compassProgress.push_back(j.Get("compass").At(i).Int());
	for (size_t i = 0; i < j.Get("discovered").Size(); ++i) d.discovered.push_back((uint8_t)(j.Get("discovered").At(i).Int() != 0));
	d.gateIds = JsonStr(j.Get("gateIds"));
	d.frameIds = JsonStr(j.Get("frameIds"));
	d.compassIds = JsonStr(j.Get("compassIds"));
	d.keyIds = JsonStr(j.Get("keyIds"));
	d.gateTransaction = j.Get("transaction").Int(0);
	return true;
}

} // namespace to4
