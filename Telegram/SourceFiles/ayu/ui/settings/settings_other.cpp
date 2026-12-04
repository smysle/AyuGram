// This is the source code of AyuGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#include "ayu/ui/settings/settings_other.h"

#include "ayu/ui/boxes/donate_qr_box.h"
#include "ayu/ui/settings/ayu_builder.h"
#include "ayu/ui/settings/settings_ayu_utils.h"
#include "ayu/ui/settings/settings_main.h"
#include "ayu/ayu_settings.h"
#include "boxes/abstract_box.h"
#include "core/application.h"
#include "core/file_utilities.h"
#include "lang/lang_text_entity.h"
#include "settings/settings_builder.h"
#include "settings/settings_common.h"
#include "ui/boxes/confirm_box.h"
#include "ui/text/text_utilities.h"
#include "ui/widgets/buttons.h"
#include "ui/wrap/vertical_layout.h"
#include "ui/integration.h"
#include "ui/painter.h"
#include "ui/rect.h"
#include "ui/vertical_list.h"
#include "window/themes/window_theme.h"
#include "window/window_controller.h"
#include "window/window_session_controller.h"
#include "lang_auto.h"

#include <QtCore/QFile>
#include <QtCore/QSaveFile>
#include <QtGui/QDesktopServices>
#include <QtGui/QGuiApplication>
#include <QtSvg/QSvgRenderer>

#include "styles/style_menu_icons.h"
#include "styles/style_settings.h"

namespace Settings {

using namespace Builder;
using namespace AyuBuilder;

namespace {

struct Asset {
	QString icon;
	QColor background;
};

Asset getAsset(const QString &name) {
	const auto isNightMode = Window::Theme::IsNightMode();
	const auto normalized = name.toLower();
	QString icon = QString(":/gui/icons/ayu/donates/%1.svg").arg(normalized);
	QColor background = isNightMode ? QColor(0xEEEEEE) : QColor(0x242B2C);
	return {
		.icon = std::move(icon),
		.background = std::move(background)
	};
}

QImage getImage(const QString &name) {
	const auto iconData = getAsset(name);

	const auto factor = style::DevicePixelRatio();
	const auto size = st::menuIconLink.size();
	auto image = QImage(
		size * factor,
		QImage::Format_ARGB32_Premultiplied);
	image.setDevicePixelRatio(factor);
	image.fill(Qt::transparent);
	{
		auto p = QPainter(&image);
		auto hq = PainterHighQualityEnabler(p);

		p.setPen(Qt::NoPen);
		p.setBrush(iconData.background);
		p.drawRoundedRect(Rect(size), size.width() / 4., size.height() / 4.);
		p.setBrush(Qt::transparent);

		auto svgIcon = QSvgRenderer(iconData.icon);
		svgIcon.render(&p, Rect(size));
	}

	return image;
}

[[nodiscard]] not_null<Ui::SettingsButton*> AddDonate(
		not_null<Ui::SettingsButton*> button,
		const QString &name) {
	const auto btnContainer = Ui::CreateChild<Ui::RpWidget>(button);
	const auto &buttonSt = button->st();
	const auto fullHeight = buttonSt.height
		+ rect::m::sum::v(buttonSt.padding);

	const auto iconWidget = Ui::CreateChild<Ui::RpWidget>(button.get());

	auto icon = getImage(name);
	iconWidget->resize(icon.size() / style::DevicePixelRatio());
	iconWidget->paintRequest(
	) | rpl::on_next([=] {
		auto p = QPainter(iconWidget);
		p.drawImage(0, 0, icon);
	}, iconWidget->lifetime());

	button->sizeValue(
	) | rpl::on_next([=](const QSize &s) {
		iconWidget->moveToLeft(
			button->st().iconLeft
				+ (st::menuIconShop.width() - iconWidget->width()) / 2,
			(s.height() - iconWidget->height()) / 2);
		btnContainer->moveToLeft(
			iconWidget->x() - (fullHeight - iconWidget->height()) / 2,
			0);
	}, iconWidget->lifetime());

	btnContainer->resize(fullHeight, fullHeight);

	return button;
}

void AddCryptoDonate(
		const QString &name,
		const QString &address,
		not_null<Ui::VerticalLayout*> container) {
	const auto button = AddDonate(
		AddButtonWithIcon(
			container,
			rpl::single(name),
			st::settingsButton),
		name);
	button->setClickedCallback([=] {
		auto box = Box(
			Ui::FillDonateQrBox,
			address,
			getAsset(name).icon);
		Ui::show(std::move(box));
	});
}

void BuildDonations(SectionBuilder &builder) {
	builder.add([](const BuildContext &ctx) {
		v::match(ctx, [&](const WidgetContext &wctx) {
			const auto container = wctx.container;

			AddSubsectionTitle(container, tr::ayu_SupportHeader());
			AddDonate(
				AddButtonWithIcon(
					container,
					rpl::single(QString("Boosty")),
					st::settingsButton),
				"boosty"
			)->setClickedCallback([=] {
				QDesktopServices::openUrl(QString("https://boosty.to/alexeyzavar"));
			});
			AddCryptoDonate("TON", QString("UQA4i8U8vP3mYUZSV3KqDQEHPwmhninEqCkkKc7BITQ652de"), container);
			AddCryptoDonate("Bitcoin", QString("bc1qdk6qq4mzq5yap3fpy0qau3246w3m3uwac9f0xd"), container);
			AddCryptoDonate("Ethereum", QString("0x405589857C8DFAb45B2027c68ad1e58877FDa347"), container);
			AddCryptoDonate("Solana", QString("8ZHQpPxpsdRjsWoBcF1dmvRM5dB6zEhJ3jMBFZjYfyHs"), container);
			AddCryptoDonate("Tron", QString("TRpbajq38qU8joThgAfKJLyEPbNjzsdPJ1"), container);
			AddSkip(container);

			AddDividerText(container,
				tr::ayu_SupportDescription2(
					lt_item,
					rpl::single(
						Ui::Text::Link(tr::ayu_SupportDescription1(tr::now), QString("tg://support"))
					),
					tr::marked));
		}, [&](const SearchContext &sctx) {
			sctx.entries->push_back({
				.id = u"ayu/donate"_q,
				.title = tr::ayu_SupportHeader(tr::now),
				.section = sctx.sectionId,
			});
		});
	});
}

void BuildCrashReporting(SectionBuilder &builder, AyuSectionBuilder &ayu) {
#ifndef TDESKTOP_DISABLE_AUTOUPDATE
	builder.addSkip();
	builder.addSubsectionTitle(tr::ayu_CategoryOther());

	ayu.addSettingToggle({
		.id = u"ayu/crashReporting"_q,
		.altIds = { u"ayu/crashlytics"_q },
		.title = tr::ayu_CrashReporting(),
		.getter = &AyuSettings::crashReporting,
		.setter = &AyuSettings::setCrashReporting,
		.icon = { &st::menuIconReport },
	});
	builder.addSkip();
	builder.addDividerText(tr::ayu_CrashReportingDescription());
#endif
}

constexpr auto kMaxImportSettingsFileSize = qint64(5) * 1024 * 1024;

[[nodiscard]] bool WriteSettingsExport(
		const QString &path,
		const QByteArray &data) {
	if (path.isEmpty() || data.isEmpty()) {
		return false;
	}
	auto file = QSaveFile(path);
	if (!file.open(QIODevice::WriteOnly)) {
		return false;
	}
	if (file.write(data) != qint64(data.size())) {
		file.cancelWriting();
		return false;
	}
	return file.commit();
}

[[nodiscard]] ImportSettingsResult ReadAndImportSettings(
		const FileDialog::OpenResult &result) {
	if (!result.remoteContent.isEmpty()) {
		if (qint64(result.remoteContent.size()) > kMaxImportSettingsFileSize) {
			return { false, false, u"File exceeds 5 MiB limit"_q };
		}
		return AyuSettings::importJson(result.remoteContent);
	}
	const auto path = result.paths.isEmpty()
		? QString()
		: result.paths.front();
	if (path.isEmpty()) {
		return { false, false, u"Empty file path"_q };
	}
	auto file = QFile(path);
	if (!file.open(QIODevice::ReadOnly)) {
		const auto error = file.errorString();
		return {
			false,
			false,
			error.isEmpty() ? u"Failed to open file"_q : error,
		};
	}
	if (file.size() > kMaxImportSettingsFileSize) {
		return { false, false, u"File exceeds 5 MiB limit"_q };
	}
	const auto data = file.read(kMaxImportSettingsFileSize + 1);
	if (file.error() != QFileDevice::NoError) {
		const auto error = file.errorString();
		return {
			false,
			false,
			error.isEmpty() ? u"Failed to read file"_q : error,
		};
	}
	if (qint64(data.size()) > kMaxImportSettingsFileSize) {
		return { false, false, u"File exceeds 5 MiB limit"_q };
	}
	return AyuSettings::importJson(data);
}

void ExportSettings(not_null<Window::SessionController*> controller) {
	const auto guard = crl::guard(controller, [=](const QString &path) {
		if (path.isEmpty()) {
			return;
		}
		const auto data = AyuSettings::exportDiffJson();
		const auto saved = WriteSettingsExport(path, data);
		controller->showToast(saved
			? tr::ayu_ExportSettingsSuccess(tr::now)
			: tr::ayu_ExportSettingsFailed(tr::now));
	});
	FileDialog::GetWritePath(
		controller->widget().get(),
		tr::ayu_ExportSettings(tr::now),
		u"JSON files (*.json)"_q,
		u"ayu_settings_backup.json"_q,
		guard);
}

void ImportSettings(not_null<Window::SessionController*> controller) {
	const auto guard = crl::guard(controller, [=](
			const FileDialog::OpenResult &openResult) {
		if (openResult.paths.isEmpty()
			&& openResult.remoteContent.isEmpty()) {
			return;
		}
		const auto result = ReadAndImportSettings(openResult);
		if (!result.ok) {
			const auto error = result.error.isEmpty()
				? u"Unknown error"_q
				: result.error;
			controller->showToast(tr::ayu_ImportSettingsFailed(
				tr::now,
				lt_error,
				error));
			return;
		}
		if (result.restartRequired) {
			controller->show(Ui::MakeConfirmBox({
				.text = tr::ayu_ImportSettingsRestart(),
				.confirmed = [] { Core::Restart(); },
				.confirmText = tr::lng_settings_restart_now(),
				.cancelText = tr::lng_settings_restart_later(),
			}));
		} else {
			controller->showToast(tr::ayu_ImportSettingsSuccess(tr::now));
		}
	});
	FileDialog::GetOpenPath(
		controller->widget().get(),
		tr::ayu_ImportSettings(tr::now),
		u"JSON files (*.json)"_q,
		guard);
}

void BuildOtherThings(SectionBuilder &builder) {
	const auto controller = builder.controller();

	builder.addSkip();
	builder.addButton({
		.id = u"ayu/registerUrlScheme"_q,
		.title = tr::ayu_RegisterURLScheme(),
		.icon = { &st::menuIconLink },
		.onClick = [=] {
			Core::Application::RegisterUrlScheme();
			controller->showToast(tr::lng_box_done(tr::now));
		},
	});
	builder.addButton({
		.id = u"ayu/exportSettings"_q,
		.title = tr::ayu_ExportSettings(),
		.icon = { &st::menuIconExportTheme },
		.onClick = [=] {
			if (controller) {
				ExportSettings(controller);
			}
		},
		.keywords = { u"export"_q, u"backup"_q, u"json"_q },
	});
	builder.addButton({
		.id = u"ayu/importSettings"_q,
		.title = tr::ayu_ImportSettings(),
		.icon = { &st::menuIconImportTheme },
		.onClick = [=] {
			if (controller) {
				ImportSettings(controller);
			}
		},
		.keywords = { u"import"_q, u"restore"_q, u"backup"_q, u"json"_q },
	});
	builder.addButton({
		.id = u"ayu/resetSettings"_q,
		.title = tr::ayu_ResetSettings(),
		.icon = { &st::menuIconRestore },
		.onClick = [=] {
			controller->show(Ui::MakeConfirmBox({
				.text = tr::ayu_ResetSettingsConfirmation(tr::rich),
				.confirmed = [=](Fn<void()> &&close) {
					AyuSettings::reset();
					controller->showToast(tr::lng_box_done(tr::now));
					close();
				},
				.confirmText = tr::lng_box_yes(),
			}));
		},
	});
	builder.addSkip();
}

const auto kMeta = BuildHelper({
	.id = AyuOther::Id(),
	.parentId = AyuMain::Id(),
	.title = &tr::ayu_CategoryOther,
	.icon = &st::menuIconFave,
}, [](SectionBuilder &builder) {
	auto ayu = AyuSectionBuilder(builder);

	builder.addSkip();
	BuildDonations(builder);
	BuildCrashReporting(builder, ayu);
	BuildOtherThings(builder);
});

} // namespace

rpl::producer<QString> AyuOther::title() {
	return tr::ayu_CategoryOther();
}

AyuOther::AyuOther(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	setupContent();
}

void AyuOther::setupContent() {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	build(content, kMeta.build);
	Ui::ResizeFitChild(this, content);
}

Type AyuOtherId() {
	return AyuOther::Id();
}

} // namespace Settings
