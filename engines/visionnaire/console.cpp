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

#include "common/algorithm.h"
#include "common/file.h"
#include "common/ptr.h"
#include "common/str-array.h"
#include "common/util.h"

#include "visionnaire/baselib/composed_file.h"
#include "visionnaire/baselib/file.h"
#include "visionnaire/baselib/t_composed_file_manager.h"
#include "visionnaire/baselib/t_xml_names.h"
#include "visionnaire/console.h"
#include "visionnaire/datastruct/data.h"
#include "visionnaire/datastruct/data_grp.h"
#include "visionnaire/datastruct/table.h"
#include "visionnaire/datastruct/type_grp.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/graphicslib/graphics.h"
#include "visionnaire/graphicslib/graphics_backend.h"
#include "visionnaire/graphicslib/picture.h"
#include "visionnaire/graphicslib/t_picture_format.h"
#include "visionnaire/graphicslib/t_picture_mem.h"
#include "visionnaire/soundengine/t_sound_manager.h"
#include "visionnaire/v501/t_sound_ffmpeg.h"
#include "visionnaire/v503/t_sound_ffmpeg.h"
#include "visionnaire/visionnaire.h"
#include "visionnaire/vscommon/c_animation.h"
#include "visionnaire/vscommon/c_font.h"
#include "visionnaire/vscommon/font_manager.h"
#include "visionnaire/vscommon/obj_access.h"
#include "visionnaire/vscommon/scripting/command.h"
#include "visionnaire/vscommon/scripting/vis_lua.h"
#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vstables/e_command.h"
#include "visionnaire/vstables/field_ids.h"
#include "visionnaire/vstables/visionaire_game.h"

namespace Visionnaire {

// The part of a file that kContentEncryptedHeader encrypts
static const uint32 kHeaderSize = 300;
// More than any version of the engine has
static const int kTableCount = 64;
static const int kActionPartTable = 8;
static const int kScriptTable = 30;
static const int kFontTable = 3;
static const int kAnimationTable = 9;
static const int kAnimationStateTable = 26;
static const unsigned int kGrey = 0x404040;
static const unsigned int kWhite = 0xFFFFFFFF;

Console::Console() : GUI::Debugger() {
	registerCmd("archives", WRAP_METHOD(Console, Cmd_archives));
	registerCmd("files", WRAP_METHOD(Console, Cmd_files));
	registerCmd("extract", WRAP_METHOD(Console, Cmd_extract));
	registerCmd("picture", WRAP_METHOD(Console, Cmd_picture));
	registerCmd("project", WRAP_METHOD(Console, Cmd_project));
	registerCmd("objects", WRAP_METHOD(Console, Cmd_objects));
	registerCmd("object", WRAP_METHOD(Console, Cmd_object));
	registerCmd("scripts", WRAP_METHOD(Console, Cmd_scripts));
	registerCmd("lua", WRAP_METHOD(Console, Cmd_lua));
	registerCmd("fonts", WRAP_METHOD(Console, Cmd_fonts));
	registerCmd("text", WRAP_METHOD(Console, Cmd_text));
	registerCmd("animation", WRAP_METHOD(Console, Cmd_animation));
	registerCmd("sounds", WRAP_METHOD(Console, Cmd_sounds));
	registerCmd("sound", WRAP_METHOD(Console, Cmd_sound));
}

Console::~Console() {
	close();
}

void Console::close() {
	clearFrame();
	delete _fonts;
	_fonts = nullptr;
	delete _sounds;
	_sounds = nullptr;
	_soundFiles.clear();

	if (_luaOpened)
		CloseCommands();
	_luaOpened = false;

	delete _project;
	_project = nullptr;
}

static const char *getExtension(const byte *data, uint32 size) {
	if (size < 12)
		return "bin";

	switch (READ_BE_UINT32(data)) {
	case MKTAG(0x89, 'P', 'N', 'G'):
		return "png";
	case MKTAG('O', 'g', 'g', 'S'):
		return "ogg";
	case MKTAG('R', 'I', 'F', 'F'):
		return READ_BE_UINT32(data + 8) == MKTAG('W', 'A', 'V', 'E') ? "wav" : "webp";
	case MKTAG('V', 'B', 'I', 'N'):
		return "vbin";
	case MKTAG(0x1A, 0x45, 0xDF, 0xA3):
		return "mkv";
	case MKTAG(0, 1, 0, 0):
		return "ttf";
	case MKTAG('O', 'T', 'T', 'O'):
		return "otf";
	default:
		break;
	}

	if (data[0] == 0xFF && data[1] == 0xD8)
		return "jpg";

	return data[0] == '<' ? "xml" : "bin";
}

bool Console::openArchive(TComposedFile &archive, const char *path) {
	if (archive.Init(wxFileName(wxString(path)), g_engine->getArchivePassword(), -1))
		return true;

	debugPrintf("'%s' could not be read as an archive\n", path);
	return false;
}

bool Console::openEntry(TFile &file, TComposedFile &archive, int index, const wxString &name) {
	if (index < 0 || index >= archive.GetNumberOfEntries())
		return false;

	Std::vector<TCharHolder> volumes;

	// Only the project knows the files of the volumes
	if (archive.IsVis5() && loadProject())
		_project->GetGame().GetStrings(kGameContainers, volumes);
	if (volumes.empty())
		return archive.Open(file, wxFileName(name), index);

	const int number = archive.GetEntry(index)->container;

	if (number < 1 || number > (int)volumes.size())
		return false;

	const wxFileName path = volumes[number - 1];
	TComposedFile volume;

	// A movie is a file of its own
	if (archive.GetEntry(index)->containerOffset == 0)
		return file.OpenRead(path);

	return volume.Init(path, g_engine->getArchivePassword(), -2) && volume.Open(file, wxFileName(name), index);
}

bool Console::readEntry(TComposedFile &archive, int index, const wxString &name, TMemoryBuffer &data) {
	const wxString password(g_engine->getArchivePassword());
	TFile file;

	if (!openEntry(file, archive, index, name))
		return false;

	if (file.IsContentCompressedChunks()) {
		TMemoryBuffer block;

		// Each block has its unpacked and its stored size before it
		while (file.ReadToBuf(block, 8) == 8) {
			const uint32 size = READ_BE_UINT32(block.GetData());
			const uint32 storedSize = READ_BE_UINT32(block.GetData() + 4);

			if (size == 0xFFEEFFEE)
				return true;
			if (storedSize == 0 || file.ReadToBuf(block, storedSize) != storedSize)
				return false;
			if (file.IsContentEncrypted())
				block.Decrypt(password, nullptr, 0);
			if (!block.Uncompress(size))
				return false;

			data.AppendData(block.GetData(), block.GetLen());
		}

		return false;
	}

	const SEntryInfo &entry = *archive.GetEntry(index);

	if (entry.byteSize == 0)
		return true;
	if (file.ReadToBuf(data, 0) != static_cast<unsigned long>(entry.byteSize))
		return false;

	if (file.IsContentEncrypted()) {
		data.Decrypt(password, nullptr, 0);
	} else if (entry.contentFlags & kContentEncryptedHeader) {
		TMemoryBuffer header;

		header.AppendData(data.GetData(), MIN<uint32>(data.GetLen(), kHeaderSize));
		header.Decrypt(password, nullptr, 0);
		memcpy(data.GetData(), header.GetData(), header.GetLen());
	} else if (file.IsPNGHeaderEncrypted() && !name.IsEmpty() && data.GetLen() >= 24) {
		TMemoryBuffer size;

		size.AppendData(data.GetData() + 16, 8);
		size.Decrypt(file.GetOriginalPath().GetName(), nullptr, 0);
		memcpy(data.GetData() + 16, size.GetData(), 8);
	}

	return !file.IsContentCompressed() || data.Uncompress(file.GetUncompressedLength());
}

bool Console::Cmd_archives(int argc, const char **argv) {
	static const char *const kPatterns[] = { "*.vis", "*.v?###", "*.v?" };
	Common::StringArray archives;

	for (int i = 0; i < ARRAYSIZE(kPatterns); i++) {
		Common::ArchiveMemberList members;

		SearchMan.listMatchingMembers(members, kPatterns[i], true);
		for (auto &member : members) {
			const Common::String path = member->getPathInArchive().toString();
			Common::ScopedPtr<Common::SeekableReadStream> stream(member->createReadStream());

			// These are found without that folder too
			if (!stream || path.hasPrefixIgnoreCase("data/noarch/game/"))
				continue;

			const uint32 magic = stream->readUint32BE();

			if (magic == MKTAG('V', 'I', 'S', '3') || magic == MKTAG('V', 'I', 'S', '5'))
				archives.push_back(path);
		}
	}

	Common::sort(archives.begin(), archives.end());
	for (auto &path : archives)
		debugPrintf("%s\n", path.c_str());

	return true;
}

bool Console::Cmd_files(int argc, const char **argv) {
	if (argc != 2) {
		debugPrintf("Usage: %s <archive>\n", argv[0]);
		debugPrintf("Flags: 1 compressed, 2 encrypted, 4 header encrypted, 8 picture size encrypted, 16 compressed in blocks\n");
		return true;
	}

	TComposedFile archive;

	if (!openArchive(archive, argv[1]))
		return true;

	debugPrintf(" Index     Offset       Size   Unpacked  Flags  Volume\n");
	for (int i = 0; i < archive.GetNumberOfEntries(); i++) {
		const SEntryInfo &entry = *archive.GetEntry(i);

		debugPrintf("%6d %10d %10d %10d  %5d  %6d\n", i, (int)entry.containerOffset, (int)entry.byteSize,
			(int)entry.uncompressedLength, (int)entry.contentFlags, (int)entry.container);
	}

	return true;
}

bool Console::Cmd_extract(int argc, const char **argv) {
	const bool all = argc >= 3 && !scumm_stricmp(argv[2], "all");

	if ((argc != 3 && argc != 4) || (!all && !Common::isDigit(argv[2][0]))) {
		debugPrintf("Usage: %s <archive> <index>|all [<file name>]\n", argv[0]);
		debugPrintf("Pictures with an encrypted size need the name that they have in the game\n");
		return true;
	}

	TComposedFile archive;

	if (!openArchive(archive, argv[1]))
		return true;

	const int first = all ? 0 : atoi(argv[2]);
	const int last = all ? archive.GetNumberOfEntries() - 1 : first;
	const wxString name(argc == 4 && !all ? argv[3] : "");
	const Common::String prefix = "dumps/" + Common::Path(argv[1]).baseName();
	int written = 0;

	if (first < 0 || last >= archive.GetNumberOfEntries()) {
		debugPrintf("The archive has %d files\n", archive.GetNumberOfEntries());
		return true;
	}

	for (int i = first; i <= last; i++) {
		const SEntryInfo &entry = *archive.GetEntry(i);
		TMemoryBuffer data;

		if (!readEntry(archive, i, name, data)) {
			debugPrintf("File %d could not be read\n", i);
			continue;
		}

		const Common::String target = Common::String::format("%s-%05d.%s", prefix.c_str(), i,
			getExtension(data.GetData(), data.GetLen()));
		Common::DumpFile out;

		if (!out.open(Common::Path(target), true)) {
			debugPrintf("'%s' could not be made\n", target.c_str());
			return true;
		}

		out.write(data.GetData(), data.GetLen());
		out.close();
		written++;

		if ((entry.contentFlags & kContentPNGHeaderEncrypted) && name.IsEmpty() && !all)
			debugPrintf("The size of the picture is still encrypted, give its name to decrypt it\n");
	}

	debugPrintf("%d of %d files written to '%s-*'\n", written, last - first + 1, prefix.c_str());
	return true;
}

bool Console::Cmd_picture(int argc, const char **argv) {
	if ((argc != 3 && argc != 4) || !Common::isDigit(argv[2][0])) {
		debugPrintf("Usage: %s <archive> <index> [<file name>]\n", argv[0]);
		debugPrintf("Pictures with an encrypted size need the name that they have in the game\n");
		return true;
	}

	TComposedFile archive;

	if (!openArchive(archive, argv[1]))
		return true;

	const int index = atoi(argv[2]);
	TFile file;

	if (index >= archive.GetNumberOfEntries()) {
		debugPrintf("The archive has %d files\n", archive.GetNumberOfEntries());
		return true;
	}
	if (!openEntry(file, archive, index, argc == 4 ? argv[3] : "")) {
		debugPrintf("File %d could not be read\n", index);
		return true;
	}

	byte magic[4] = { 0, 0, 0, 0 };

	file.ReadMem(magic, 4);
	if (READ_BE_UINT32(magic) != MKTAG(0x89, 'P', 'N', 'G')) {
		debugPrintf("File %d is not a PNG picture\n", index);
		return true;
	}

	TPicturePNG format;
	Common::ScopedPtr<TPictureMEM> picture(new TPictureMEM());
	int width, height;

	if (!format.ReadHeader(file, &width, &height)) {
		debugPrintf("The size of the picture could not be read%s\n",
			file.IsPNGHeaderEncrypted() ? ", it needs the name of the file" : "");
		return true;
	}

	picture->SetImageSize(width, height);
	if (!picture->InitMemory(true) || !format.ReadData(file, *picture)) {
		debugPrintf("The picture could not be read\n");
		return true;
	}

	debugPrintf("%d x %d pixels\n", width, height);
	clearFrame();
	g_engine->showPicture(picture.release());
	return false;
}

bool Console::loadProject() {
	if (_project)
		return true;

	const char *archive = g_engine->getMainArchive();
	const wxString password(g_engine->getArchivePassword());

	if (!TComposedFileManager::InitMainContainer(wxFileName(wxString(archive)), password)) {
		debugPrintf("'%s' could not be read as an archive\n", archive);
		return false;
	}

	// The project is the last file of a VIS3 archive, a VIS5 one finds it by name
	const TComposedFile *container = TComposedFileManager::GetMainContainer();
	Common::String name = "game.veb";

	if (!container->IsVis5())
		name = Common::String::format("%s#v#-01#%05d#", archive, MAX<int>(container->GetNumberOfEntries() - 1, 0));

	const wxFileName path((wxString(name)));
	int version = 0;

	TVisionaire::SetVisPlayerMode(true);
	_project = new TVisionaireGame();

	// As in the game, the loading screens are read first, then the rest
	if (_project->Load(path, password, eSaveGame::kValue0, TLoadingTypeEnum::kValue0, &version, nullptr, nullptr)) {
		g_projectVersion = version;
		if (_project->LoadDataGame(path, password, TLoadingTypeEnum::kValue1, false, nullptr, nullptr)) {
			openArchives(password);
			return true;
		}
	}

	debugPrintf("The project could not be read\n");
	delete _project;
	_project = nullptr;
	return false;
}

void Console::openArchives(const wxString &password) {
	const wxFileName mainArchive((wxString(g_engine->getMainArchive())));
	const TVisObjRef game = _project->GetGame();
	Std::vector<TCharHolder> names;

	game.GetStrings(kGameContainers, names);

	if (!names.empty()) {
		TComposedFileManager::Init(mainArchive, password, names);
		return;
	}

	TComposedFileManager::Init(mainArchive, password,
		game.GetInt(kGameGameComposedFiles), wxFileName(game.GetPath(kGameGameComposedFile)),
		game.GetInt(kGameSceneComposedFiles), wxFileName(game.GetPath(kGameSceneComposedFile)),
		game.GetInt(kGameCharacterComposedFiles), wxFileName(game.GetPath(kGameCharacterComposedFile)),
		game.GetInt(kGameInterfaceComposedFiles), wxFileName(game.GetPath(kGameInterfaceComposedFile)),
		game.GetInt(kGameMovieComposedFiles), wxFileName(game.GetPath(kGameMovieComposedFile)));
}

bool Console::openLua() {
	if (!loadProject())
		return false;

	if (!_luaOpened) {
		const TStandardPaths paths;

		InitCommands(_project, wxString(paths.GetConfigDir()), paths.GetResourcesDir(true), wxString());
		_luaOpened = true;
	}

	return true;
}

bool Console::openGraphics() {
	if (!loadProject())
		return false;

	if (!_fonts) {
		const TVisionaireObject *game = _project->GetMainObject();
		const wxPoint *size = game->GetPoint(kGameWindowResolution);
		TGraphicsStartup startup;
		TVList fonts;

		startup.gameResolution = startup.windowSize = wxSize(size->x, size->y);
		startup.nearestNeighbor = game->GetBool(kGameNearestNeighborInterpolation);
		if (!CreateGraphicsBackend(startup)) {
			debugPrintf("The graphics could not be started\n");
			return false;
		}

		_control.InitControl(size->x, size->y);
		_control.SetCurrent();
		_fonts = new TFontManager();
		_project->GetList(kFontTable, fonts, true);
		_fonts->Initialize(fonts);
	}

	return true;
}

bool Console::openSounds() {
	if (!loadProject())
		return false;
	if (_sounds)
		return true;

	if (g_engineVersion >= EngineVersion::k503)
		_sounds = new V503::TSoundFFMPEG();
	else
		_sounds = new V501::TSoundFFMPEG();

	Common::HashMap<Common::String, bool, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> known;
	const auto add = [&](const wxString &path) {
		const Common::String name(path.mb_str().c_str());
		Common::String lower = name;

		lower.toLowercase();
		if ((lower.contains(".ogg") || lower.contains(".opus")) && !known.contains(name)) {
			known[name] = true;
			_soundFiles.push_back(path);
		}
	};

	for (int i = 0; i < kTableCount; i++) {
		TTable *table = nullptr;

		if (!_project->GetTable(i, &table) || !table)
			continue;

		for (const TVisionaireObject *object : table->GetObjects()) {
			for (const TTypeData *type : table->GetTypeGroup()->GetTypes()) {
				void *value = object->GetData()->GetData(*type);

				if (!value)
					continue;

				if (type->GetType() == eTypeData::kPath) {
					add(GetRefPath(value));
				} else if (type->GetType() == eTypeData::kPathList) {
					for (const TCharHolder &path : GetRefVPath(value))
						add(path);
				} else if (type->GetType() == eTypeData::kTextList) {
					for (const TTextLanguage &text : GetRefVText(value))
						add(text.audioFile);
				}
			}
		}
	}

	return true;
}

void Console::updateSounds() {
	if (_sounds)
		_sounds->Update();
}

void Console::clearFrame() {
	_shownFont = -1;
	delete _animation;
	_animation = nullptr;
}

bool Console::drawFrame() {
	if (_shownFont == -1 && !_animation)
		return false;

	const int width = graphics->GetWidth();
	const int height = graphics->GetHeight();

	graphics->DrawBox(wxRect(0, 0, width, height), kGrey, 1.0f);

	if (_animation) {
		if (_animation->IsFinished())
			_animation->Start(false, 100.0f);

		_animation->SetCurrentSprite(false);

		if (TPictureIO *sprite = _animation->GetCurrentSprite()) {
			const wxPoint position = sprite->GetPosition();

			sprite->SetPosition(_animation->GetCurrentSpritePosition(), -1.0f);
			sprite->Draw(1.0f, kWhite);
			sprite->SetPosition(position, -1.0f);
		}
	} else {
		_fonts->SetCurrentFont(TVisObjRef(findObject(kFontTable, _shownFont)));

		Std::list<wxString> lines;
		Std::vector<int> widths;

		_fonts->PerformAutoLineBreak(_shownText, lines);
		for (const wxString &line : lines) {
			wxPoint size;

			_fonts->GetTextDimension(line, size);
			widths.push_back(size.x);
		}

		_fonts->PrintTextLines(lines, widths, TextAlignmentEnum::kCenter, wxPoint(width / 2, height / 3), 1.0f, false, nullptr);
	}

	graphics->Swap();
	return true;
}

TTable *Console::findTable(const char *text) {
	int number = atoi(text);
	TTable *table = nullptr;

	if (!Common::isDigit(text[0]))
		number = _project->GetTableIdentifierByPluralName(wxString(text), false);

	if (number < 0 || number >= kTableCount || !_project->GetTable(number, &table) || !table) {
		debugPrintf("There is no table '%s'\n", text);
		return nullptr;
	}

	return table;
}

TVisionaireObject *Console::findObject(int number, int id) {
	TTable *table = nullptr;
	TVisionaireObject *object = nullptr;

	if (_project->GetTable(number, &table) && table)
		object = table->GetObject(TId(id, number));

	if (!object)
		debugPrintf("Table %d has no object %d\n", number, id);

	return object;
}

bool Console::Cmd_project(int argc, const char **argv) {
	if (!loadProject())
		return true;

	debugPrintf("Version %d, revision %d\n", g_projectVersion, _project->GetRevision());
	debugPrintf("Table  Objects  Name\n");

	for (int i = 0; i < kTableCount; i++) {
		TTable *table = nullptr;

		if (_project->GetTable(i, &table) && table && table->GetCount() > 0)
			debugPrintf("%5d  %7d  %s\n", i, (int)table->GetCount(), _project->GetTableNamePlural(i, false).mb_str().c_str());
	}

	return true;
}

bool Console::Cmd_objects(int argc, const char **argv) {
	if (argc != 2) {
		debugPrintf("Usage: %s <table>\n", argv[0]);
		debugPrintf("The table is a number or a name of the list that 'project' gives\n");
		return true;
	}

	if (!loadProject())
		return true;

	const TTable *table = findTable(argv[1]);

	if (table) {
		for (const TVisionaireObject *object : table->GetObjects())
			debugPrintf("%6d  %s\n", object->GetId24(), object->GetName().mb_str());
	}

	return true;
}

bool Console::Cmd_object(int argc, const char **argv) {
	if (argc != 3) {
		debugPrintf("Usage: %s <table> <id>\n", argv[0]);
		return true;
	}

	if (!loadProject())
		return true;

	TTable *table = findTable(argv[1]);

	if (!table)
		return true;

	TVisionaireObject *object = !Common::isDigit(argv[2][0]) ? nullptr :
		table->GetObject(TId(atoi(argv[2]), table->GetIdentifier()));

	if (!object) {
		debugPrintf("The table has no object %s\n", argv[2]);
		return true;
	}

	debugPrintf("%s\n", object->GetName().mb_str());

	for (const TTypeData *type : table->GetTypeGroup()->GetTypes()) {
		void *value = object->GetData()->GetData(*type);

		if (value)
			debugPrintf("%s: %s\n", TXMLNames::GetString(type->GetDescription()).mb_str().c_str(),
				TData::ToString(type->GetType(), value, _project).mb_str().c_str());
	}

	return true;
}

bool Console::Cmd_fonts(int argc, const char **argv) {
	if (!openGraphics())
		return true;

	for (const TCFont *font : _fonts->GetFonts()) {
		const TVisObjRef &object = font->GetFontObject();
		const bool isLink = !object.GetLink(kFontFont).IsEmpty();

		debugPrintf("%6d  %-8s  %3d high  %s\n", object.GetObjectPointer()->GetId24(),
			isLink ? "link" : (object.GetBool(kFontTrueTypeFont) ? "TrueType" : "picture"), font->GetLineHeight(),
			object.GetName().mb_str());
	}

	return true;
}

bool Console::Cmd_text(int argc, const char **argv) {
	if (argc < 3 || !Common::isDigit(argv[1][0])) {
		debugPrintf("Usage: %s <font id> <text>\n", argv[0]);
		return true;
	}

	if (!openGraphics())
		return true;

	const int id = atoi(argv[1]);
	Common::String text;

	if (!findObject(kFontTable, id))
		return true;

	for (int i = 2; i < argc; i++)
		text += Common::String(i > 2 ? " " : "") + argv[i];

	clearFrame();
	_shownFont = id;
	_shownText = wxString(text);
	return false;
}

bool Console::Cmd_animation(int argc, const char **argv) {
	if (argc != 2 || !Common::isDigit(argv[1][0])) {
		debugPrintf("Usage: %s <id>\n", argv[0]);
		return true;
	}

	if (!openGraphics())
		return true;

	TVisionaireObject *object = findObject(kAnimationTable, atoi(argv[1]));

	if (!object)
		return true;

	const TVisObjRef data(object);

	clearFrame();
	_animation = new TCAnimation(_project->CreateActiveObject(kAnimationStateTable, data), data);
	_animation->Start(false, 100.0f);

	// The animations of characters are drawn around the point where the character stands
	const wxPoint center = *data.GetPoint(kAnimationCenter);

	if (center != wxPoint())
		_animation->SetPosition(wxPoint(graphics->GetWidth() / 2, graphics->GetHeight() * 3 / 4), 100.0f);

	return false;
}

bool Console::Cmd_sounds(int argc, const char **argv) {
	if (argc > 2) {
		debugPrintf("Usage: %s [<part of the name>]\n", argv[0]);
		return true;
	}

	if (!openSounds())
		return true;

	Common::String wanted(argc == 2 ? argv[1] : "");

	wanted.toLowercase();
	for (uint i = 0; i < _soundFiles.size(); i++) {
		const Common::String name(_soundFiles[i].mb_str().c_str());
		Common::String lower = name;

		lower.toLowercase();
		if (lower.contains(wanted))
			debugPrintf("%6d  %s\n", (int)i, name.c_str());
	}

	return true;
}

bool Console::Cmd_sound(int argc, const char **argv) {
	if (argc > 2 || (argc == 2 && !Common::isDigit(argv[1][0]) && scumm_stricmp(argv[1], "stop"))) {
		debugPrintf("Usage: %s [<number that 'sounds' gives>|stop]\n", argv[0]);
		return true;
	}

	if (!openSounds())
		return true;

	if (argc == 1) {
		Std::list<wxString> lines;

		_sounds->PrintSounds(lines);
		for (const wxString &line : lines)
			debugPrintf("%s\n", line.mb_str().c_str());
		return true;
	}

	if (!Common::isDigit(argv[1][0])) {
		_sounds->CleanUp();
		return true;
	}

	const uint number = atoi(argv[1]);

	if (number >= _soundFiles.size()) {
		debugPrintf("There are %d sounds\n", (int)_soundFiles.size());
		return true;
	}

	const wxFileName file(_soundFiles[number]);
	int id;

	// The later engines have the volume in decibels
	if (g_engineVersion >= EngineVersion::k503)
		id = _sounds->Play(file, TVisObjRef(), 0, 0, false, TSoundTypeEnum::kSound, 0, 0);
	else
		id = _sounds->Play(file, 100, 0, false, TSoundTypeEnum::kSound, false, 0);

	if (id == -1) {
		debugPrintf("The sound could not be played\n");
		return true;
	}

	debugPrintf("Sound %d, %d milliseconds\n", id, _sounds->GetDuration(id));
	return false;
}

bool Console::Cmd_scripts(int argc, const char **argv) {
	if (!openLua())
		return true;

	TTable *table = nullptr;
	int count = 0, errors = 0;

	if (_project->GetTable(kScriptTable, &table) && table) {
		for (TVisionaireObject *object : table->GetObjects()) {
			count++;
			if (!checkScript(*object, kScriptScript))
				errors++;
		}
	}

	if (_project->GetTable(kActionPartTable, &table) && table) {
		for (TVisionaireObject *object : table->GetObjects()) {
			const int command = object->GetInt(kActionPartCommand);

			if (command == kCommandRunPartScript || command == kCommandIfScript) {
				count++;
				if (!checkScript(*object, kActionPartString))
					errors++;
			}
		}
	}

	debugPrintf("%d scripts, %d with errors (%s)\n", count, errors, isLua54() ? "Lua 5.4" : "Lua 5.1");
	return true;
}

bool Console::checkScript(const TVisionaireObject &object, int field) {
	wxString code = object.GetStr(field);

	code.Replace(wxString("<br/>"), wxString("\n"), true);

	const Common::String text(code.mb_str());
	const Common::String name = Common::String::format("%s %s", IdStrStd(object.GetId()).c_str(), object.GetName().mb_str());
	const bool result = luaL_loadbuffer(L, text.c_str(), text.size(), name.c_str()) == 0;

	if (!result)
		debugPrintf("%s\n", lua_tostring(L, -1));
	lua_pop(L, 1);
	return result;
}

bool Console::Cmd_lua(int argc, const char **argv) {
	if (argc < 2) {
		debugPrintf("Usage: %s <code>\n", argv[0]);
		debugPrintf("For example: %s return #Scenes, game.name\n", argv[0]);
		return true;
	}

	if (!openLua())
		return true;

	Common::String code;

	for (int i = 1; i < argc; i++)
		code += Common::String(i > 1 ? " " : "") + argv[i];

	const int top = lua_gettop(L);

	if (luaL_loadstring(L, code.c_str()) != 0 || lua_pcall(L, 0, LUA_MULTRET, 0) != 0) {
		const char *message = lua_tostring(L, -1);

		debugPrintf("%s\n", message ? message : "error");
	} else {
		for (int i = top + 1; i <= lua_gettop(L); i++) {
			lua_getglobal(L, "tostring");
			lua_pushvalue(L, i);
			if (lua_pcall(L, 1, 1, 0) == 0 && lua_isstring(L, -1))
				debugPrintf("%s\n", lua_tostring(L, -1));
			lua_pop(L, 1);
		}
	}

	lua_settop(L, top);
	return true;
}

} // End of namespace Visionnaire
