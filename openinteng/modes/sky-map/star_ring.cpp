// star_ring.cpp: see star_ring.h. Written 2026-12-30 for the AvP port. AVP_OpenInteng's own code: see License.txt.

#include "star_ring.h"

#include <stdio.h>

#include "sky_ring.h"    // the game's materials (SkyRing::MaterialRing)
#include "star_air.h"    // StarAir_TintFrom: a colour as typed

namespace
{
	// ONE ROW OF THE TUNING FORM: its words, which number of the ring it is, how many figures it has after the point (the record keeps whole numbers: 1400 is
	// 1.4 with 3 of them), and its range, the game's own. The colour is the one row that isn't a number (places -1)
	struct Row
	{
		char const *label;
		char const *name;     // how a refusal names it
		int StarSystem::Ring::*number;
		int places;
		int least, most;
	};

	int const kColourRow = 4;

	Row const rows[host::kStarRingRows] =
	{
		{ "Inner edge, in the planet's radii (over 1)", "the inner edge", &StarSystem::Ring::inner, 3, StarSystem::kLeastRingInner, StarSystem::kMostRingOuter },
		{ "Outer edge, in the planet's radii (up to 20)", "the outer edge", &StarSystem::Ring::outer, 3, StarSystem::kLeastRingInner, StarSystem::kMostRingOuter },
		{ "Tilt from its equator, degrees (0 to 90)", "the tilt", &StarSystem::Ring::tilt, 2, 0, StarSystem::kMostRingTilt },
		{ "Direction of the tilt, degrees (0 to 359.99)", "the tilt's direction", &StarSystem::Ring::tiltWay, 2, 0, StarSystem::kMostAngle },
		{ "Colour, RRGGBB (FFFFFF: the material's own)", "the colour", &StarSystem::Ring::colour, -1, 0, StarSystem::kMostTint },
		{ "Brightness, percent (0 to 400)", "the brightness", &StarSystem::Ring::brightness, 0, 0, StarSystem::kMostRingPercent },
		{ "Density, percent (0 to 200)", "the density", &StarSystem::Ring::density, 0, 0, StarSystem::kMostRingDensity },
		{ "Number of bands (1 to 8)", "the number of bands", &StarSystem::Ring::shown, 0, 1, StarSystem::kMostRingShown },
		{ "Width of the gaps, percent (0 to 400)", "the gaps' width", &StarSystem::Ring::gapWidth, 0, 0, StarSystem::kMostRingPercent },
	};

	int Scale(int places)
	{
		int scale = 1;

		for (int i = 0; i < places; i++)
		{
			scale *= 10;
		}

		return scale;
	}

	// A whole number with a point put in it, and no 0 at its end past the point: 1400 with 3 places is "1.4", 2000 is "2"
	std::string Shown(int value, int places)
	{
		int const scale = Scale(places);
		std::string words = std::to_string(value / scale);

		if (value % scale != 0)
		{
			std::string after = std::to_string(scale + value % scale).substr(1);   // its 0s in front kept: 1005 is "1.005"

			while (!after.empty() && after.back() == '0')
			{
				after.pop_back();
			}

			words += "." + after;
		}

		return words;
	}

	// Typed text into that whole number: 1 to 6 figures, and a point with 1 to `places` figures after it. No sign, no space, no comma. Six figures and three
	// more stay far under what an int holds
	bool Typed(std::string const &text, int places, int *value)
	{
		size_t const point = text.find('.');
		std::string const whole = text.substr(0, point);
		std::string after = (point == std::string::npos) ? std::string() : text.substr(point + 1);

		if (whole.empty() || whole.size() > 6 || (point != std::string::npos && (after.empty() || after.size() > (size_t)places)))
		{
			return false;
		}

		after.resize((size_t)places, '0');

		int made = 0;

		for (char const c : whole + after)
		{
			if (c < '0' || c > '9')
			{
				return false;
			}

			made = made * 10 + (c - '0');
		}

		*value = made;
		return true;
	}

	// An unknown material's name as words: its bytes up to the first 0
	std::string OwnName(StarSystem::Ring const &ring)
	{
		std::string name;

		for (unsigned char const letter : ring.material)
		{
			if (letter == 0)
			{
				break;
			}

			name += (char)letter;
		}

		return name;
	}
}

std::vector<std::string> host::StarRing_Choices(StarSystem::Ring const &ring)
{
	std::vector<std::string> choices;

	choices.push_back("None");

	for (int which = 0; which < SkyRing::kMaterials; which++)
	{
		choices.push_back(SkyRing::MaterialNumber(which).words);
	}

	if (!StarSystem::NoRing(ring) && SkyRing::MaterialOf(ring) < 0)
	{
		choices.push_back(OwnName(ring));
	}

	return choices;
}

int host::StarRing_ChoiceOf(StarSystem::Ring const &ring)
{
	int const material = SkyRing::MaterialOf(ring);

	return StarSystem::NoRing(ring) ? 0 : (material >= 0) ? material + 1 : SkyRing::kMaterials + 1;
}

std::string host::StarRing_Words(StarSystem::Ring const &ring)
{
	return StarRing_Choices(ring)[(size_t)StarRing_ChoiceOf(ring)] + (StarRing_Tuned(ring) ? " (tuned)" : "");
}

bool host::StarRing_Tuned(StarSystem::Ring const &ring)
{
	int const material = SkyRing::MaterialOf(ring);

	return !StarSystem::NoRing(ring) && material >= 0 && !StarSystem::SameRing(ring, SkyRing::MaterialRing(material));
}

StarSystem::Ring host::StarRing_Picked(StarSystem::Ring const &ring, int choice)
{
	if (choice == 0)
	{
		return StarSystem::Ring{};
	}

	return (choice >= 1 && choice <= SkyRing::kMaterials) ? SkyRing::MaterialRing(choice - 1) : ring;
}

std::vector<std::string> host::StarRing_Labels()
{
	std::vector<std::string> labels;

	for (Row const &row : rows)
	{
		labels.push_back(row.label);
	}

	return labels;
}

std::vector<std::string> host::StarRing_Numbers(StarSystem::Ring const &ring)
{
	std::vector<std::string> numbers;

	for (Row const &row : rows)
	{
		if (row.places < 0)
		{
			char words[8];

			snprintf(words, sizeof(words), "%06X", (unsigned)(ring.*row.number) & 0xFFFFFFu);
			numbers.push_back(words);   // black is 000000 here: an empty box is no colour (StarRing_FromTyped)
		}
		else
		{
			numbers.push_back(Shown(ring.*row.number, row.places));
		}
	}

	return numbers;
}

bool host::StarRing_FromTyped(std::vector<std::string> const &typed, StarSystem::Ring *ring, std::string *why)
{
	if (!ring || !why || typed.size() != kStarRingRows)
	{
		return false;
	}

	StarSystem::Ring made = *ring;

	for (size_t i = 0; i < kStarRingRows; i++)
	{
		Row const &row = rows[i];
		int value = 0;

		if (row.places < 0)
		{
			if (typed[i].empty() || !StarAir_TintFrom(typed[i], &value))
			{
				*why = std::string(row.name) + " is six hexadecimal digits, RRGGBB (FFFFFF: the material's own)";
				return false;
			}
		}
		else if (!Typed(typed[i], row.places, &value) || value < row.least || value > row.most)
		{
			*why = std::string(row.name) + " is a number from " + Shown(row.least, row.places) + " to " + Shown(row.most, row.places) +
				(row.places > 0 ? ", with at most " + std::to_string(row.places) + " decimals" : ", with no decimals");
			return false;
		}

		made.*row.number = value;
	}

	if (made.outer <= made.inner)
	{
		*why = "the outer edge is farther out than the inner edge";
		return false;
	}

	if (char const *const problem = StarSystem::RingProblem(StarSystem::kPlanet, made))
	{
		*why = std::string("the game would refuse it: ") + problem;
		return false;
	}

	*ring = made;
	return true;
}

bool host::StarRing_CanWear(StarSystem::System const &system, int body)
{
	return body >= 0 && body < system.count && body < StarSystem::kMostBodies && system.bodies[body].kind == StarSystem::kPlanet;
}

bool host::StarRing_Set(StarSystem::System *system, int body, StarSystem::Ring const &ring, std::string *words)
{
	if (!system || !StarRing_CanWear(*system, body))
	{
		if (words)
		{
			*words = "only a planet wears a ring";
		}

		return false;
	}

	if (char const *const problem = StarSystem::RingProblem(StarSystem::kPlanet, ring))
	{
		if (words)
		{
			*words = std::string("the game would refuse its ring: ") + problem;
		}

		return false;
	}

	system->bodies[body].ring = ring;
	return true;
}

std::string host::StarRing_ChangeWords(StarSystem::Ring const &was, StarSystem::Ring const &now)
{
	if (StarSystem::SameRing(was, now))
	{
		return "";
	}

	std::string const before = StarRing_Words(was), after = StarRing_Words(now);

	return before == after ? "ring tuned" : "ring " + before + " to " + after;
}
