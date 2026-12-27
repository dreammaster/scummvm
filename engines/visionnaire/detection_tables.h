/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

namespace Visionnaire {

const PlainGameDescriptor visionnaireGames[] = {
	{ "annasquest", "Anna's Quest" },
	{ "chainsofsatinav", "The Dark Eye: Chains of Satinav" },
	{ "deponia1", "Deponia" },
	{ "deponia2", "Chaos on Deponia" },
	{ "deponia3", "Goodbye Deponia" },
	{ "deponia4", "Deponia Doomsday" },
	{ "dudebeer", "Dude, Where Is My Beer?" },
	{ "harveysneweyes", "Edna & Harvey: Harvey's New Eyes" },
	{ "nightoftherabbit", "The Night of the Rabbit" },
	{ "ninenoirlives", "Nine Noir Lives" },
	{ "notanotherweekend", "Not Another Weekend" },
	{ "pillars1", "The Pillars of the Earth" },
	{ "pillars2", "The Pillars of the Earth: Book 2" },
	{ "whisperedworld", "The Whispered World" },
	{ "whisperedworldse", "The Whispered World Special Edition" },
	{ 0, 0 }
};

// The games hold several languages in the one set of files, so no language is given.
const VisionnaireGameDescription gameDescriptions[] = {
	{
		{
			"annasquest",
			nullptr,
			AD_ENTRY1s("data.vis", "ad47005195ed11e418b30f7391e54dea", 26469327),
			Common::UNK_LANG,
			Common::kPlatformLinux,
			ADGF_UNSTABLE,
			GUIO1(GUIO_NONE)
		},
		EngineVersion::k503,
		"c6VjEfDsCywy2s"
	},

	{
		{
			"chainsofsatinav",
			nullptr,
			AD_ENTRY1s("data.vis", "19d8a115519c4447d8f1248a0e45f1c3", 67654968),
			Common::UNK_LANG,
			Common::kPlatformLinux,
			ADGF_UNSTABLE,
			GUIO1(GUIO_NONE)
		},
		EngineVersion::k503,
		"TRWqb2ogoAoXJ7"
	},

	// The Windows and Linux releases have the same file
	{
		{
			"deponia1",
			nullptr,
			AD_ENTRY1s("data.vis", "3ec6fc17a016a844c362147652d329cc", 81012812),
			Common::UNK_LANG,
			Common::kPlatformUnknown,
			ADGF_UNSTABLE,
			GUIO1(GUIO_NONE)
		},
		EngineVersion::k501d2019,
		"ykgT6QsrRNv9XR"
	},

	{
		{
			"deponia2",
			nullptr,
			AD_ENTRY1s("data.vis", "1eab8196c3a5b5582bfcbe4026a87cdd", 55904517),
			Common::UNK_LANG,
			Common::kPlatformLinux,
			ADGF_UNSTABLE,
			GUIO1(GUIO_NONE)
		},
		EngineVersion::k425,
		"aqy4rnsmsd8jTw"
	},

	{
		{
			"deponia3",
			nullptr,
			AD_ENTRY1s("data.vis", "13d727e604973f94fd29cceb15d4eda0", 75826529),
			Common::UNK_LANG,
			Common::kPlatformLinux,
			ADGF_UNSTABLE,
			GUIO1(GUIO_NONE)
		},
		EngineVersion::k425,
		"kML8jCwHeNtdY3"
	},

	{
		{
			"deponia4",
			nullptr,
			AD_ENTRY1s("data.vis", "23df6f7aa24ae10f32048b9bbb48b6d0", 78066964),
			Common::UNK_LANG,
			Common::kPlatformLinux,
			ADGF_UNSTABLE,
			GUIO1(GUIO_NONE)
		},
		EngineVersion::k501d2017,
		"RHgPi6dmqvu6uT"
	},

	{
		{
			"dudebeer",
			nullptr,
			AD_ENTRY1s("dwimb.vis", "04eec11f0accefb88f50ce98273a1a15", 461941926),
			Common::UNK_LANG,
			Common::kPlatformLinux,
			ADGF_UNSTABLE,
			GUIO1(GUIO_NONE)
		},
		EngineVersion::k53,
		"AGAME4VISPL4"
	},

	{
		{
			"harveysneweyes",
			nullptr,
			AD_ENTRY1s("data.vis", "4e6a6a0d10fa2fd54473d94a9629211b", 45980291),
			Common::UNK_LANG,
			Common::kPlatformLinux,
			ADGF_UNSTABLE,
			GUIO1(GUIO_NONE)
		},
		EngineVersion::k425,
		"C88EuCDBXvEwKh"
	},

	{
		{
			"nightoftherabbit",
			nullptr,
			AD_ENTRY1s("data.vis", "72edea3432601ae2c4c324e9fc177679", 69007934),
			Common::UNK_LANG,
			Common::kPlatformLinux,
			ADGF_UNSTABLE,
			GUIO1(GUIO_NONE)
		},
		EngineVersion::k503,
		"vBdK3x8pXRGNhg"
	},

	{
		{
			"ninenoirlives",
			nullptr,
			AD_ENTRY1s("NineNoirLives.vis", "4103e72ab6776ea7d6bd59c2fbc2b5a9", 380922350),
			Common::UNK_LANG,
			Common::kPlatformLinux,
			ADGF_UNSTABLE,
			GUIO1(GUIO_NONE)
		},
		EngineVersion::k53,
		"AGAME4VISPL4"
	},

	{
		{
			"notanotherweekend",
			nullptr,
			AD_ENTRY1s("naw.vis", "c664bbda3e5f2bc2544f383df8d1ee1d", 247218325),
			Common::UNK_LANG,
			Common::kPlatformLinux,
			ADGF_UNSTABLE,
			GUIO1(GUIO_NONE)
		},
		EngineVersion::k53,
		"AGAME4VISPL4"
	},

	// The two books only differ in the size of the file
	{
		{
			"pillars1",
			nullptr,
			AD_ENTRY1s("data.vis", "6dedd5b94225a7354b264de7b6e34777", 158722215),
			Common::UNK_LANG,
			Common::kPlatformLinux,
			ADGF_UNSTABLE,
			GUIO1(GUIO_NONE)
		},
		EngineVersion::k501d2019,
		"gEuXFatgDHPmQ4"
	},

	{
		{
			"pillars2",
			nullptr,
			AD_ENTRY1s("data.vis", "6dedd5b94225a7354b264de7b6e34777", 158722256),
			Common::UNK_LANG,
			Common::kPlatformLinux,
			ADGF_UNSTABLE,
			GUIO1(GUIO_NONE)
		},
		EngineVersion::k501d2019,
		"gEuXFatgDHPmQ4"
	},

	{
		{
			"whisperedworld",
			nullptr,
			AD_ENTRY1s("data.vis", "8527a40ec14a6eaeee008e537dd27ce5", 126638352),
			Common::UNK_LANG,
			Common::kPlatformWindows,
			ADGF_UNSTABLE,
			GUIO1(GUIO_NONE)
		},
		EngineVersion::k2009,
		"VSADV3PL"
	},

	{
		{
			"whisperedworldse",
			nullptr,
			AD_ENTRY1s("data.vis", "beb62c629c5b074785f3b3271ff52337", 115227396),
			Common::UNK_LANG,
			Common::kPlatformLinux,
			ADGF_UNSTABLE,
			GUIO1(GUIO_NONE)
		},
		EngineVersion::k425,
		"KabPoomkPy96kY"
	},

	{ AD_TABLE_END_MARKER, EngineVersion::k2009, nullptr }
};

} // End of namespace Visionnaire
