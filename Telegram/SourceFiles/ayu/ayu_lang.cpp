// This is the source code of AyuGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#include "ayu/ayu_lang.h"

#include "base/algorithm.h"
#include "core/application.h"
#include "core/core_settings.h"
#include "lang/lang_instance.h"
#include "storage/localstorage.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <array>

// hard-coded languages
std::map<QString, QString> langMapping = {
	{"pt-br", "pt"},
	{"zh-hans-beta", "zh-hans"},
	{"zh-hant-beta", "zh-hant"},
	{"zh-hans-raw", "zh-hans"},
	{"zh-hant-raw", "zh-hant"},
};

constexpr auto kPluralPostfixes = std::array{
	QLatin1String("_zero", 5),
	QLatin1String("_one", 4),
	QLatin1String("_two", 4),
	QLatin1String("_few", 4),
	QLatin1String("_many", 5),
	QLatin1String("_other", 6),
};

AyuLanguage *AyuLanguage::instance = nullptr;

AyuLanguage::AyuLanguage() = default;

void AyuLanguage::init() {
	if (!instance) instance = new AyuLanguage;
	instance->loadCachedLanguage();
}

AyuLanguage *AyuLanguage::currentInstance() {
	return instance;
}

QString AyuLanguage::getCacheDir() const {
	return cWorkingDir() + u"tdata/ayu/languages/"_q;
}

QString AyuLanguage::getCachePath(const QString &langId) const {
	return getCacheDir() + langId + u".json"_q;
}

void AyuLanguage::loadCachedLanguage() {
	const auto langPackId = Lang::GetInstance().id();
	const auto langPackBaseId = Lang::GetInstance().baseId();
	auto finalLangPackId = langMapping.contains(langPackId) ? langMapping[langPackId] : langPackId;

	if (finalLangPackId.isEmpty()) {
		finalLangPackId = langPackBaseId;
	}
	if (finalLangPackId.isEmpty()) {
		return;
	}

	const auto cachePath = getCachePath(finalLangPackId);
	auto loadedLangId = finalLangPackId;
	QFile file(cachePath);
	if (!file.exists()) {
		if (langPackBaseId.isEmpty() || langPackBaseId == finalLangPackId) {
			return;
		}
		const auto basePath = getCachePath(langPackBaseId);
		if (!QFile::exists(basePath)) {
			return;
		}
		file.setFileName(basePath);
		loadedLangId = langPackBaseId;
	}

	if (file.open(QIODevice::ReadOnly)) {
		const auto data = file.readAll().trimmed();
		file.close();

		QJsonParseError error{};
		const auto doc = QJsonDocument::fromJson(data, &error);
		if (error.error == QJsonParseError::NoError && doc.isObject()) {
			_cachedLangId = loadedLangId;
			_cachedJson = data;
			LOG(("Loading cached AyuGram language: %1").arg(loadedLangId));
			applyLanguageJson(doc);
		}
	}
}

void AyuLanguage::saveCachedLanguage(const QByteArray &json, const QString &langId) {
	const auto cacheDir = getCacheDir();
	QDir().mkpath(cacheDir);

	const auto cachePath = getCachePath(langId);
	QFile file(cachePath);
	if (file.open(QIODevice::WriteOnly)) {
		file.write(json);
		file.close();
		LOG(("Cached AyuGram language: %1").arg(langId));
	}
}

void AyuLanguage::fetchLanguage(const QString &id, const QString &baseId) {
	auto finalLangPackId = langMapping.contains(id) ? langMapping[id] : id;
	_currentLangId = finalLangPackId.isEmpty() ? baseId : finalLangPackId;

	if (Core::App().settings().proxy().isEnabled()) {
		const auto proxy = Core::App().settings().proxy().selected();
		if (proxy.type == MTP::ProxyData::Type::Socks5 || proxy.type == MTP::ProxyData::Type::Http) {
			const auto networkProxy = ToNetworkProxy(ToDirectIpProxy(Core::App().settings().proxy().selected()));
			networkManager.setProxy(networkProxy);
		}
	}

	// using `jsdelivr` since China (...and maybe other?) users have some problems with GitHub
	// https://crowdin.com/project/ayugram/discussions/6
	QUrl url;
	if (!finalLangPackId.isEmpty() && !baseId.isEmpty() && !needFallback) {
		url.setUrl(qsl("https://cdn.jsdelivr.net/gh/AyuGram/Languages@l10n_main/values/langs/%1/Shared.json").arg(
			finalLangPackId));
	} else {
		url.setUrl(qsl("https://cdn.jsdelivr.net/gh/AyuGram/Languages@l10n_main/values/langs/%1/Shared.json").arg(
			needFallback ? baseId : finalLangPackId));
	}
	if (const auto previous = base::take(_chkReply)) {
		previous->disconnect(this);
		previous->abort();
		previous->deleteLater();
	}

	_chkReply = networkManager.get(QNetworkRequest(url));
	connect(
		_chkReply,
		&QNetworkReply::errorOccurred,
		this,
		&AyuLanguage::fetchError);
	connect(
		_chkReply,
		&QNetworkReply::finished,
		this,
		&AyuLanguage::fetchFinished);
}

void AyuLanguage::fetchFinished() {
	const auto reply = base::take(_chkReply);
	if (!reply) {
		return;
	}
	reply->deleteLater();

	const auto langPackBaseId = Lang::GetInstance().baseId();
	const auto langPackId = Lang::GetInstance().id();
	const auto statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();

	if (statusCode == 404 && !langPackId.isEmpty() && !langPackBaseId.isEmpty() && !needFallback) {
		LOG(("AyuGram Language not found! Fallback to main language: %1...").arg(langPackBaseId));
		needFallback = true;
		reply->disconnect(this);
		fetchLanguage(QString(), langPackBaseId);
		return;
	}

	if (reply->error() != QNetworkReply::NoError) {
		return;
	}

	const auto result = reply->readAll().trimmed();
	if (_currentLangId == _cachedLangId && result == _cachedJson) {
		return;
	}

	QJsonParseError error{};
	const auto doc = QJsonDocument::fromJson(result, &error);
	if (error.error == QJsonParseError::NoError && doc.isObject()) {
		_cachedLangId = _currentLangId;
		_cachedJson = result;
		saveCachedLanguage(result, _currentLangId);
		applyLanguageJson(doc);
	} else {
		LOG(("Incorrect language JSON File."));
	}
}

void AyuLanguage::fetchError(QNetworkReply::NetworkError e) {
	LOG(("Network error: %1").arg(e));

	if (e == QNetworkReply::NetworkError::ContentNotFoundError) {
		if (const auto reply = base::take(_chkReply)) {
			reply->disconnect(this);
			reply->deleteLater();
		}
		const auto baseId = Lang::GetInstance().baseId();
		const auto id = Lang::GetInstance().id();

		if (!id.isEmpty() && !baseId.isEmpty() && !needFallback) {
			LOG(("AyuGram Language not found! Fallback to main language: %1...").arg(baseId));
			needFallback = true;
			fetchLanguage(QString(), baseId);
		} else {
			LOG(("AyuGram Language not found!"));
		}
	}
}

void AyuLanguage::applyLanguageJson(QJsonDocument doc) {
	const auto json = doc.object();
	auto &lang = Lang::GetInstance();
	for (auto it = json.constBegin(); it != json.constEnd(); ++it) {
		const auto brokenKey = it.key();
		if (brokenKey.endsWith(u"_Android"_q)) {
			continue;
		}

		auto key = u"ayu_"_q + brokenKey;
		auto val = it.value().toString();
		if (val.contains(u"&amp;"_q)) {
			val.replace(u"&amp;"_q, u"&"_q);
		}

		for (const auto &suffix : kPluralPostfixes) {
			if (key.endsWith(suffix)) {
				key[key.size() - suffix.size()] = QChar('#');
				break;
			}
		}

		if (key.endsWith(u"_PC"_q)) {
			key.chop(3);
		}

		if (val.contains(u"%1$d"_q)) {
			if (!val.contains(u"%2$d"_q)) {
				val.replace(u"%1$d"_q, u"{count}"_q);
			} else {
				val.replace(u"%1$d"_q, u"{count1}"_q);
				val.replace(u"%2$d"_q, u"{count2}"_q);
			}
		} else if (val.contains(u"%1$s"_q)) {
			if (!val.contains(u"%2$s"_q)) {
				val.replace(u"%1$s"_q, u"{item}"_q);
			} else {
				val.replace(u"%1$s"_q, u"{item1}"_q);
				val.replace(u"%2$s"_q, u"{item2}"_q);
			}
		}

		const auto keyUtf8 = key.toUtf8();
		lang.resetValue(keyUtf8);
		lang.applyValue(keyUtf8, val.toUtf8());
	}
	lang.updatePluralRules();
}
