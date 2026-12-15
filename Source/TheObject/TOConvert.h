// Section coordinates (m1, m2, m3) in metres <-> Unreal world (X = m3, Y = m1, Z = m2) in centimetres.
#pragma once

#include "CoreMinimal.h"
#include "TO4View.h"

namespace TOConvert
{
	inline FVector Point(const to4::Vec3& V)
	{
		return FVector((float)(V.z * 100.0), (float)(V.x * 100.0), (float)(V.y * 100.0));
	}
	inline FVector Dir(const to4::Vec3& V)
	{
		return FVector((float)V.z, (float)V.x, (float)V.y);
	}
	inline FLinearColor Color(const to4::Vec3& V, float A = 1.0f)
	{
		return FLinearColor((float)V.x, (float)V.y, (float)V.z, A);
	}
	inline FLinearColor Four(const to4::Vec4& V)
	{
		return FLinearColor((float)V.v[0], (float)V.v[1], (float)V.v[2], (float)V.v[3]);
	}
	inline FString Text(const std::string& S)
	{
		return FString(UTF8_TO_TCHAR(S.c_str()));
	}
	inline std::string Narrow(const FString& S)
	{
		return std::string(TCHAR_TO_UTF8(*S));
	}
}
