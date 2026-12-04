// This is the source code of AyuGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#pragma once

#include "ui/text/text_entity.h"

#include <QtCore/QString>
#include <vector>

namespace Ayu::Translator::Html {

enum class MarkupFormat {
	Plain,
	IdHtml,
	Html,
};

struct EncodedMessage {
	QString encoded;
	EntitiesInText sourceEntities;
	MarkupFormat format = MarkupFormat::Plain;
};

[[nodiscard]] QString entitiesToHtml(const TextWithEntities &text);
[[nodiscard]] TextWithEntities htmlToEntities(const QString &text);

[[nodiscard]] EncodedMessage encodeForTranslation(
	const TextWithEntities &text,
	MarkupFormat format);
[[nodiscard]] TextWithEntities decodeFromTranslation(
	const QString &translated,
	const EncodedMessage &encoded);
[[nodiscard]] std::vector<TextWithEntities> splitPreservingEntities(
	const TextWithEntities &text,
	int maxChunkLength);
[[nodiscard]] TextWithEntities joinPreservingEntities(
	const std::vector<TextWithEntities> &parts,
	const QString &separator = u"\n"_q);

} // namespace Ayu::Translator::Html
