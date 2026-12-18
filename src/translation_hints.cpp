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

#include "translation_hints.h"

#include "ass_dialogue.h"
#include "include/aegisub/context.h"
#include "subs_controller.h"

#include <libaegisub/cajun/elements.h>
#include <libaegisub/exception.h>
#include <libaegisub/io.h>
#include <libaegisub/json.h>
#include <libaegisub/log.h>

namespace {

std::string get_string(json::Object const& obj, const char *key) {
	auto it = obj.find(key);
	if (it == obj.end()) return "";
	try {
		return static_cast<json::String const&>(it->second);
	}
	catch (json::Exception const&) {
		return "";
	}
}

bool get_int(json::Object const& obj, const char *key, int &out) {
	auto it = obj.find(key);
	if (it == obj.end()) return false;
	try {
		out = static_cast<int>(static_cast<json::Integer const&>(it->second));
		return true;
	}
	catch (json::Exception const&) { }
	try {
		out = static_cast<int>(static_cast<json::Double const&>(it->second));
		return true;
	}
	catch (json::Exception const&) {
		return false;
	}
}

}

TranslationHints::TranslationHints(agi::Context *c)
: c(c)
, file_open_connection(c->subsController->AddFileOpenListener(&TranslationHints::OnFileOpen, this))
{
}

TranslationHints::~TranslationHints() = default;

agi::fs::path TranslationHints::HintsPathFor(agi::fs::path const& subtitles) {
	agi::fs::path p = subtitles;
	p += ".hints.json";
	return p;
}

void TranslationHints::OnFileOpen() {
	auto subs = c->subsController->Filename();
	hints_path = agi::fs::FileExists(subs) ? HintsPathFor(subs) : agi::fs::path();
	loaded_mtime = {};
	Clear();
	Refresh();
}

void TranslationHints::Clear() {
	by_start.clear();
	loaded = false;
}

bool TranslationHints::Refresh() {
	if (hints_path.empty()) {
		// The file may have been saved for the first time since it was opened
		auto subs = c->subsController->Filename();
		if (!agi::fs::FileExists(subs)) return false;
		hints_path = HintsPathFor(subs);
	}

	if (!agi::fs::FileExists(hints_path)) {
		if (!loaded) return false;
		Clear();
		loaded_mtime = {};
		HintsChanged();
		return true;
	}

	std::filesystem::file_time_type mtime;
	try {
		mtime = agi::fs::ModifiedTime(hints_path);
	}
	catch (agi::Exception const&) {
		return false;
	}
	if (loaded && mtime == loaded_mtime) return false;

	Load();
	loaded_mtime = mtime;
	HintsChanged();
	return true;
}

void TranslationHints::Load() {
	Clear();
	try {
		auto stream = agi::io::Open(hints_path);
		json::UnknownElement root = agi::json_util::parse(*stream);
		json::Object const& obj = root;
		auto it = obj.find("hints");
		if (it == obj.end()) return;
		json::Array const& hints = it->second;
		for (auto const& elem : hints) {
			json::Object const& h = elem;
			int start;
			if (!get_int(h, "start", start)) continue;
			TranslationHint hint;
			hint.source = get_string(h, "source");
			hint.text = get_string(h, "text");
			hint.note = get_string(h, "note");
			if (hint.text.empty()) continue;
			by_start[start].push_back(std::move(hint));
		}
		loaded = true;
	}
	catch (json::Exception const& e) {
		LOG_E("translation_hints") << "Bad hints file " << hints_path << ": " << e.what();
		Clear();
	}
	catch (agi::Exception const& e) {
		LOG_E("translation_hints") << "Cannot read hints file " << hints_path << ": " << e.GetMessage();
		Clear();
	}
}

TranslationHint const *TranslationHints::ForLine(AssDialogue const *line) const {
	if (!line || !loaded) return nullptr;
	auto it = by_start.find(int(line->Start));
	if (it == by_start.end()) return nullptr;
	auto const& candidates = it->second;
	std::string const& text = line->Text.get();
	for (auto const& h : candidates)
		if (h.source == text) return &h;
	for (auto const& h : candidates)
		if (h.text == text) return &h;
	return &candidates.front();
}
