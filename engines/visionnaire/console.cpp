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
#include "visionnaire/console.h"
#include "visionnaire/graphicslib/t_picture_format.h"
#include "visionnaire/graphicslib/t_picture_mem.h"
#include "visionnaire/visionnaire.h"

namespace Visionnaire {

// The part of a file that kContentEncryptedHeader encrypts
static const uint32 kHeaderSize = 300;

Console::Console() : GUI::Debugger() {
	registerCmd("archives", WRAP_METHOD(Console, Cmd_archives));
	registerCmd("files", WRAP_METHOD(Console, Cmd_files));
	registerCmd("extract", WRAP_METHOD(Console, Cmd_extract));
	registerCmd("picture", WRAP_METHOD(Console, Cmd_picture));
}

Console::~Console() {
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

bool Console::readEntry(TComposedFile &archive, int index, const wxString &name, TMemoryBuffer &data) {
	const wxString password(g_engine->getArchivePassword());
	TFile file;

	if (!archive.Open(file, wxFileName(name), index))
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

		if (entry.container != 1) {
			debugPrintf("File %d is in volume %d\n", i, (int)entry.container);
			continue;
		}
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

	if (!archive.Open(file, wxFileName(argc == 4 ? argv[3] : ""), index)) {
		debugPrintf("The archive has %d files\n", archive.GetNumberOfEntries());
		return true;
	}
	if (archive.GetEntry(index)->container != 1) {
		debugPrintf("File %d is in volume %d\n", index, (int)archive.GetEntry(index)->container);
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
	g_engine->showPicture(picture.release());
	return false;
}

} // End of namespace Visionnaire
