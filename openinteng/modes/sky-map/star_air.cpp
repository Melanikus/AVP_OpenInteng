// star_air.cpp: see star_air.h. Written 2026-12-08 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt.

#include "star_air.h"

#include <stdio.h>
#include <string.h>

#include "sun_light.h"   // the game's airs (SunSums::AirOf, kAirs)

static_assert(StarSystem::kMostAir == SunSums::kAirs, "the record names exactly the game's airs, so every choice has one");

namespace
{
	// A body's name as words: its 32 bytes, up to the first 0
	std::string NameOf(StarSystem::Body const &body)
	{
		return std::string(body.name, strnlen(body.name, sizeof(body.name)));
	}

	int HexDigit(char c)
	{
		return (c >= '0' && c <= '9') ? c - '0' : (c >= 'a' && c <= 'f') ? c - 'a' + 10 : (c >= 'A' && c <= 'F') ? c - 'A' + 10 : -1;
	}
}

std::vector<std::string> host::StarAir_Choices()
{
	std::vector<std::string> choices;

	choices.push_back("VACUUM");   // air kind 0: no air (star_air.h, THE CHOICE)

	for (int air = 0; air < SunSums::kAirs; air++)
	{
		choices.push_back(SunSums::AirOf(air).name);
	}

	return choices;
}

bool host::StarAir_TintFrom(std::string const &text, int *tint)
{
	if (!tint)
	{
		return false;
	}

	if (text.empty())
	{
		*tint = 0;
		return true;
	}

	size_t const from = (text[0] == '#') ? 1 : 0;

	if (text.size() != from + 6)
	{
		return false;
	}

	int value = 0;

	for (size_t i = from; i < text.size(); i++)
	{
		int const digit = HexDigit(text[i]);

		if (digit < 0)
		{
			return false;
		}

		value = value * 16 + digit;
	}

	*tint = value;
	return true;
}

std::string host::StarAir_TintWords(int tint)
{
	if (tint <= 0 || tint > StarSystem::kMostTint)
	{
		return "";
	}

	char words[8];

	snprintf(words, sizeof(words), "%06X", (unsigned)tint);
	return words;
}

bool host::StarAir_Set(StarSystem::System *system, int body, int airChoice, std::string const &tintText, std::string *words)
{
	std::string said;
	bool done = false;
	int tint = 0;

	if (!system || body < 0 || body >= system->count || body >= StarSystem::kMostBodies)
	{
		said = "no such body to give an air";
	}
	else if (system->bodies[body].kind != StarSystem::kPlanet && system->bodies[body].kind != StarSystem::kMoon)
	{
		said = NameOf(system->bodies[body]) + " is a star: only a planet or a moon has an air";
	}
	else if (airChoice < 0 || airChoice > StarSystem::kMostAir)
	{
		said = "no such air";
	}
	else if (!StarAir_TintFrom(tintText, &tint))
	{
		said = "the tint is six hexadecimal digits, RRGGBB, or nothing for the air's own sky";
	}
	else if (airChoice == 0 && tint != 0)
	{
		said = "a tint needs an air: pick one, or clear the tint";
	}
	else
	{
		system->bodies[body].airKind = airChoice;
		system->bodies[body].airTint = tint;
		said = NameOf(system->bodies[body]) + ": " + (airChoice == 0 ? std::string("no air said (the level's own)") :
			std::string("air ") + SunSums::AirOf(airChoice - 1).name + (tint == 0 ? ", its own day sky" : ", tint " + StarAir_TintWords(tint)));
		done = true;
	}

	if (words)
	{
		*words = said;
	}

	return done;
}

// THE WIND (star_air.h): one number a body, kWindByDefault until windSet says it was set
static int windOf[StarSystem::kMostBodies] = {};
static bool windSet[StarSystem::kMostBodies] = {};

int host::StarAir_WindOf(int body)
{
	return (body >= 0 && body < StarSystem::kMostBodies && windSet[body]) ? windOf[body] : kWindByDefault;
}

bool host::StarAir_WindFrom(std::string const &text, int *kmh)
{
	if (!kmh || text.empty() || text.size() > 4)
	{
		return false;
	}

	int value = 0;

	for (char c : text)
	{
		if (c < '0' || c > '9')
		{
			return false;
		}

		value = value * 10 + (c - '0');
	}

	if (value > kMostWind)
	{
		return false;
	}

	*kmh = value;
	return true;
}

void host::StarAir_SetWind(int body, int kmh)
{
	if (body >= 0 && body < StarSystem::kMostBodies)
	{
		windOf[body] = (kmh < 0) ? 0 : (kmh > kMostWind) ? kMostWind : kmh;
		windSet[body] = true;
	}
}

void host::StarAir_ForgetWinds()
{
	for (int body = 0; body < StarSystem::kMostBodies; body++)
	{
		windOf[body] = 0;
		windSet[body] = false;
	}
}

host::StarAirWinds host::StarAir_Winds()
{
	StarAirWinds winds;

	for (int body = 0; body < StarSystem::kMostBodies; body++)
	{
		winds.kmh[body] = windOf[body];
		winds.set[body] = windSet[body];
	}

	return winds;
}

void host::StarAir_PutWinds(StarAirWinds const &winds)
{
	for (int body = 0; body < StarSystem::kMostBodies; body++)
	{
		windOf[body] = winds.kmh[body];
		windSet[body] = winds.set[body];
	}
}

void host::StarAir_RenumberWinds(std::vector<int> const &newNumber)
{
	StarAirWinds const old = StarAir_Winds();
	StarAirWinds made;   // nothing set: a number no body takes keeps none

	for (size_t body = 0; body < newNumber.size() && body < (size_t)StarSystem::kMostBodies; body++)
	{
		int const now = newNumber[body];

		if (now >= 0 && now < StarSystem::kMostBodies)
		{
			made.kmh[now] = old.kmh[body];
			made.set[now] = old.set[body];
		}
	}

	StarAir_PutWinds(made);
}

void host::StarAir_UnnumberWinds(std::vector<int> const &newNumber, StarAirWinds const &before)
{
	StarAirWinds const now = StarAir_Winds();
	StarAirWinds made;   // nothing set past newNumber's end

	for (size_t body = 0; body < newNumber.size() && body < (size_t)StarSystem::kMostBodies; body++)
	{
		int const after = newNumber[body];
		bool const kept = after >= 0 && after < StarSystem::kMostBodies;

		made.kmh[body] = kept ? now.kmh[after] : before.kmh[body];
		made.set[body] = kept ? now.set[after] : before.set[body];
	}

	StarAir_PutWinds(made);
}
