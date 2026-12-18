// Copyright (c) 2026, Aegisub contributors
//
// Permission to use, copy, modify, and distribute this software for any
// purpose with or without fee is hereby granted, provided that the above
// copyright notice and this permission notice appear in all copies.
//
// THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
// WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
// MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
// ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
// WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
// ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
// OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
//
// Aegisub Project http://www.aegisub.org/

/// @file translation_hints.h
/// @brief Translation suggestions read from a sidecar file next to the subtitles
/// @ingroup main_ui
///
/// The sidecar `<subtitles>.hints.json` is written by an external tool and
/// looks like:
///
///     {"version": 1, "hints": [
///       {"start": 60000, "source": "I'm Griffith.", "text": "Jestem Griffith.", "note": "optional"}
///     ]}
///
/// `start` is the line start time in milliseconds, `source` the text the hint
/// was made for (optional, used to pick between lines with the same start),
/// `text` the suggested line text and `note` an optional remark shown below it.

#pragma once

#include <libaegisub/fs.h>
#include <libaegisub/signal.h>

#include <map>
#include <string>
#include <vector>

namespace agi { struct Context; }
class AssDialogue;

struct TranslationHint {
	std::string source;
	std::string text;
	std::string note;
};

class TranslationHints {
	agi::Context *c;
	agi::signal::Connection file_open_connection;

	agi::fs::path hints_path;
	std::filesystem::file_time_type loaded_mtime{};
	bool loaded = false;
	std::map<int, std::vector<TranslationHint>> by_start;

	agi::signal::Signal<> HintsChanged;

	void OnFileOpen();
	void Load();
	void Clear();

public:
	TranslationHints(agi::Context *c);
	~TranslationHints();

	/// Path of the sidecar file for a subtitles file
	static agi::fs::path HintsPathFor(agi::fs::path const& subtitles);

	/// Reload the sidecar if it appeared, changed or disappeared on disk
	/// @return true if the set of hints changed
	bool Refresh();

	/// Are there any hints for the open file?
	bool Available() const { return loaded && !by_start.empty(); }

	/// Hint for a line, or nullptr when there is none
	TranslationHint const *ForLine(AssDialogue const *line) const;

	DEFINE_SIGNAL_ADDERS(HintsChanged, AddChangeListener)
};
