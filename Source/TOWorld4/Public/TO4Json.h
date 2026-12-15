// Minimal JSON document model. No exceptions, deterministic, used by manifests, saves and settings.
#pragma once

#include "TO4Math.h"

#ifndef TOWORLD4_API
#define TOWORLD4_API
#endif

namespace to4
{

class TOWORLD4_API JsonValue
{
public:
	enum Kind { Null, Bool, Number, String, Array, Object };

	JsonValue() : kind(Null), num(0.0), flag(false) {}
	static JsonValue MakeNumber(double v) { JsonValue j; j.kind = Number; j.num = v; return j; }
	static JsonValue MakeBool(bool v) { JsonValue j; j.kind = Bool; j.flag = v; return j; }
	static JsonValue MakeString(const std::string& v) { JsonValue j; j.kind = String; j.str = v; return j; }
	static JsonValue MakeArray() { JsonValue j; j.kind = Array; return j; }
	static JsonValue MakeObject() { JsonValue j; j.kind = Object; return j; }

	Kind kind;
	double num;
	bool flag;
	std::string str;
	std::vector<JsonValue> items;                           // Array values or Object values
	std::vector<std::string> keys;                          // Object keys, same order as items

	bool IsNull() const { return kind == Null; }
	size_t Size() const { return items.size(); }
	const JsonValue& At(size_t i) const;
	const JsonValue& Get(const char* key) const;            // null value when absent
	bool Has(const char* key) const;
	double Num(double def = 0.0) const { return kind == Number ? num : def; }
	int Int(int def = 0) const { return kind == Number ? (int)std::floor(num + 0.5) : def; }
	bool Flag(bool def = false) const { return kind == Bool ? flag : (kind == Number ? num != 0.0 : def); }
	std::string Str(const std::string& def = std::string()) const { return kind == String ? str : def; }
	Vec4 V4(const Vec4& def = Vec4()) const;
	Vec3 V3(const Vec3& def = Vec3()) const;

	void Push(const JsonValue& v) { items.push_back(v); }
	void Set(const std::string& key, const JsonValue& v);
	void SetVec(const std::string& key, const double* d, int n);
	std::string Write() const;

	// Returns false and fills err on malformed input.
	static bool Parse(const char* text, size_t size, JsonValue& out, std::string& err);

private:
	void WriteTo(std::string& out) const;
};

} // namespace to4
