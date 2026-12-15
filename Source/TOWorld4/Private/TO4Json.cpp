#include "TO4Json.h"

#include <cstdio>
#include <cstdlib>

namespace to4
{

static const JsonValue& NullJson()
{
	static const JsonValue n;
	return n;
}

const JsonValue& JsonValue::At(size_t i) const { return i < items.size() ? items[i] : NullJson(); }

const JsonValue& JsonValue::Get(const char* key) const
{
	for (size_t i = 0; i < keys.size(); ++i)
		if (keys[i] == key) return items[i];
	return NullJson();
}

bool JsonValue::Has(const char* key) const
{
	for (size_t i = 0; i < keys.size(); ++i)
		if (keys[i] == key) return true;
	return false;
}

Vec4 JsonValue::V4(const Vec4& def) const
{
	if (kind != Array || items.size() != 4) return def;
	return Vec4(items[0].Num(), items[1].Num(), items[2].Num(), items[3].Num());
}

Vec3 JsonValue::V3(const Vec3& def) const
{
	if (kind != Array || items.size() != 3) return def;
	return Vec3(items[0].Num(), items[1].Num(), items[2].Num());
}

void JsonValue::Set(const std::string& key, const JsonValue& v)
{
	kind = Object;
	for (size_t i = 0; i < keys.size(); ++i)
		if (keys[i] == key) { items[i] = v; return; }
	keys.push_back(key);
	items.push_back(v);
}

void JsonValue::SetVec(const std::string& key, const double* d, int n)
{
	JsonValue a = MakeArray();
	for (int i = 0; i < n; ++i) a.Push(MakeNumber(d[i]));
	Set(key, a);
}

static void WriteString(const std::string& s, std::string& out)
{
	out += '"';
	for (size_t i = 0; i < s.size(); ++i)
	{
		const unsigned char ch = (unsigned char)s[i];
		if (ch == '"' || ch == '\\') { out += '\\'; out += (char)ch; }
		else if (ch == '\n') out += "\\n";
		else if (ch < 0x20) { char b[8]; std::snprintf(b, sizeof(b), "\\u%04x", ch); out += b; }
		else out += (char)ch;
	}
	out += '"';
}

void JsonValue::WriteTo(std::string& out) const
{
	switch (kind)
	{
	case Null: out += "null"; break;
	case Bool: out += flag ? "true" : "false"; break;
	case Number:
	{
		char b[40];
		if (num == std::floor(num) && std::fabs(num) < 1e15) std::snprintf(b, sizeof(b), "%.0f", num);
		else std::snprintf(b, sizeof(b), "%.17g", num);
		out += b;
		break;
	}
	case String: WriteString(str, out); break;
	case Array:
		out += '[';
		for (size_t i = 0; i < items.size(); ++i) { if (i) out += ','; items[i].WriteTo(out); }
		out += ']';
		break;
	case Object:
		out += '{';
		for (size_t i = 0; i < items.size(); ++i)
		{
			if (i) out += ',';
			WriteString(keys[i], out);
			out += ':';
			items[i].WriteTo(out);
		}
		out += '}';
		break;
	}
}

std::string JsonValue::Write() const { std::string s; WriteTo(s); return s; }

namespace
{
struct JsonReader
{
	const char* p;
	const char* e;
	std::string err;
	int depth;

	void Ws() { while (p < e && (*p == ' ' || *p == '\n' || *p == '\t' || *p == '\r')) ++p; }
	bool Fail(const char* m) { if (err.empty()) err = m; return false; }

	bool Str(std::string& out)
	{
		if (p >= e || *p != '"') return Fail("string expected");
		++p;
		while (p < e && *p != '"')
		{
			if (*p == '\\')
			{
				if (++p >= e) return Fail("bad escape");
				const char c = *p++;
				if (c == 'n') out += '\n';
				else if (c == 't') out += '\t';
				else if (c == 'r') out += '\r';
				else if (c == 'b') out += '\b';
				else if (c == 'f') out += '\f';
				else if (c == 'u')
				{
					if (e - p < 4) return Fail("bad unicode");
					unsigned code = 0;
					for (int i = 0; i < 4; ++i)
					{
						const char h = *p++;
						code <<= 4;
						if (h >= '0' && h <= '9') code |= (unsigned)(h - '0');
						else if (h >= 'a' && h <= 'f') code |= (unsigned)(h - 'a' + 10);
						else if (h >= 'A' && h <= 'F') code |= (unsigned)(h - 'A' + 10);
						else return Fail("bad unicode");
					}
					if (code < 0x80) out += (char)code;
					else if (code < 0x800) { out += (char)(0xC0 | (code >> 6)); out += (char)(0x80 | (code & 63)); }
					else { out += (char)(0xE0 | (code >> 12)); out += (char)(0x80 | ((code >> 6) & 63)); out += (char)(0x80 | (code & 63)); }
				}
				else out += c;
			}
			else out += *p++;
		}
		if (p >= e) return Fail("unterminated string");
		++p;
		return true;
	}

	bool Value(JsonValue& out)
	{
		if (++depth > 64) return Fail("too deep");
		Ws();
		if (p >= e) return Fail("unexpected end");
		bool ok = true;
		if (*p == '{')
		{
			out.kind = JsonValue::Object;
			++p;
			Ws();
			if (p < e && *p == '}') ++p;
			else
				for (;;)
				{
					Ws();
					std::string k;
					if (!Str(k)) { ok = false; break; }
					Ws();
					if (p >= e || *p != ':') { ok = Fail("colon expected"); break; }
					++p;
					out.keys.push_back(k);
					out.items.push_back(JsonValue());
					if (!Value(out.items.back())) { ok = false; break; }
					Ws();
					if (p < e && *p == ',') { ++p; continue; }
					if (p < e && *p == '}') { ++p; break; }
					ok = Fail("object separator expected");
					break;
				}
		}
		else if (*p == '[')
		{
			out.kind = JsonValue::Array;
			++p;
			Ws();
			if (p < e && *p == ']') ++p;
			else
				for (;;)
				{
					out.items.push_back(JsonValue());
					if (!Value(out.items.back())) { ok = false; break; }
					Ws();
					if (p < e && *p == ',') { ++p; continue; }
					if (p < e && *p == ']') { ++p; break; }
					ok = Fail("array separator expected");
					break;
				}
		}
		else if (*p == '"') { out.kind = JsonValue::String; ok = Str(out.str); }
		else if (e - p >= 4 && std::strncmp(p, "true", 4) == 0) { out.kind = JsonValue::Bool; out.flag = true; p += 4; }
		else if (e - p >= 5 && std::strncmp(p, "false", 5) == 0) { out.kind = JsonValue::Bool; out.flag = false; p += 5; }
		else if (e - p >= 4 && std::strncmp(p, "null", 4) == 0) { out.kind = JsonValue::Null; p += 4; }
		else
		{
			char buf[64];
			int n = 0;
			while (p < e && n < 63 && ((*p >= '0' && *p <= '9') || *p == '-' || *p == '+' || *p == '.' || *p == 'e' || *p == 'E')) buf[n++] = *p++;
			buf[n] = 0;
			char* end = nullptr;
			out.kind = JsonValue::Number;
			out.num = std::strtod(buf, &end);
			if (n == 0 || end == buf || !std::isfinite(out.num)) ok = Fail("number expected");
		}
		--depth;
		return ok;
	}
};
} // namespace

bool JsonValue::Parse(const char* text, size_t size, JsonValue& out, std::string& err)
{
	JsonReader r;
	r.p = text;
	r.e = text + size;
	r.depth = 0;
	out = JsonValue();
	if (!r.Value(out)) { err = r.err.empty() ? "parse error" : r.err; out = JsonValue(); return false; }
	r.Ws();
	if (r.p != r.e) { err = "trailing data"; out = JsonValue(); return false; }
	return true;
}

} // namespace to4
