// This is the source code of AyuGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#pragma once

#include "ayu/ayu_settings.h"

#include <QtCore/QString>
#include <vector>

namespace Ayu::UrlHygiene {

struct ParseRulesResult {
	bool ok = false;
	int errorLine = 0;
	std::vector<LinkPreviewRule> rules;
};

[[nodiscard]] QString rewriteLinkPreviewUrl(
	const QString &url,
	const std::vector<LinkPreviewRule> &rules);
[[nodiscard]] QString rewriteLinkPreviewUrl(const QString &url);

[[nodiscard]] QString formatRulesForEditor(
	const std::vector<LinkPreviewRule> &rules);
[[nodiscard]] ParseRulesResult parseRulesFromEditor(const QString &text);

[[nodiscard]] QString stripTrackingParams(const QString &url);

} // namespace Ayu::UrlHygiene
