// This is the source code of AyuGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#pragma once

#include "ayu/ayu_settings.h"
#include "translate_provider.h"

#include <memory>

namespace Main {
class Session;
} // namespace Main

namespace Ui {

class Show;

[[nodiscard]] std::unique_ptr<TranslateProvider> CreateAyuTranslateProvider(
	not_null<Main::Session*> session,
	TranslationProvider provider);

} // namespace Ui

namespace Ayu::Translator {

void ShowTranslateDraftBox(
	std::shared_ptr<Ui::Show> show,
	not_null<Main::Session*> session,
	TextWithEntities draft,
	Fn<void(TextWithEntities)> apply);

} // namespace Ayu::Translator
