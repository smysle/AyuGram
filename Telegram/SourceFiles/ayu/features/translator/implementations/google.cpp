// This is the source code of AyuGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#include "ayu/features/translator/implementations/google.h"

#include "ayu/features/translator/html_parser.h"

#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QJsonValue>
#include <QtCore/QPointer>
#include <QtCore/QStringList>
#include <QtCore/QStringView>
#include <QtCore/QTimer>
#include <QtCore/QUrl>
#include <QtGui/QTextDocument>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QNetworkRequest>
#include <algorithm>
#include <memory>

namespace Ayu::Translator {

namespace {

constexpr auto kGoogleTranslateUrl = "https://translate-pa.googleapis.com/v1/translateHtml";
constexpr auto kGoogleContentType = "application/json+protobuf";
constexpr auto kGoogleDefaultApiKey = "AIzaSyATBXajvzQLTDHEQbcpq0Ihe0vWDHmO520";

constexpr auto kMaxBrTagSearchLen = 8;
constexpr auto kMaxEntitySearchLen = 33;

[[nodiscard]] bool parseNumericEntityDigits(
		QStringView digits,
		int base,
		uint32 &out) {
	if (digits.isEmpty()) {
		return false;
	}
	auto value = uint32(0);
	for (const auto ch : digits) {
		const auto uc = ch.unicode();
		auto digit = -1;
		if (uc >= '0' && uc <= '9') {
			digit = int(uc - '0');
		} else if (base == 16 && uc >= 'a' && uc <= 'f') {
			digit = 10 + int(uc - 'a');
		} else if (base == 16 && uc >= 'A' && uc <= 'F') {
			digit = 10 + int(uc - 'A');
		} else {
			return false;
		}
		if (value > (0x10FFFFu - uint32(digit)) / uint32(base)) {
			return false;
		}
		value = value * uint32(base) + uint32(digit);
	}
	out = value;
	return value > 0
		&& value <= 0x10FFFFu
		&& (value < 0xD800u || value > 0xDFFFu);
}

[[nodiscard]] bool isAsciiAlpha(QChar ch) {
	const auto uc = ch.unicode();
	return (uc >= 'a' && uc <= 'z') || (uc >= 'A' && uc <= 'Z');
}

[[nodiscard]] bool isAsciiAlphaNum(QChar ch) {
	const auto uc = ch.unicode();
	return isAsciiAlpha(ch) || (uc >= '0' && uc <= '9');
}

QString decodeHtmlEntities(const QString &text) {
	if (!text.contains(QChar('&')) && !text.contains(QChar('<'))) {
		return text;
	}

	QString result;
	result.reserve(text.size());
	const auto view = QStringView(text);
	const auto len = view.size();
	auto i = decltype(len)(0);

	const auto decodeWithTextDocument = [&] {
		QTextDocument doc;
		doc.setHtml(text);
		return doc.toPlainText();
	};

	while (i < len) {
		const auto ch = view[i];
		if (ch == QChar('<')) {
			const auto remaining = len - i - 1;
			const auto closeRel = view.mid(
				i + 1,
				std::min(remaining, decltype(len)(kMaxBrTagSearchLen))
			).indexOf(QChar('>'));
			if (closeRel != -1) {
				const auto rawTag = view.mid(i + 1, closeRel);
				if (rawTag.size() >= 2
					&& rawTag.left(2).compare(
						QLatin1String("br"),
						Qt::CaseInsensitive) == 0) {
					const auto rest = rawTag.mid(2).trimmed();
					if (rest.isEmpty() || rest == QLatin1String("/")) {
						result.append(QChar('\n'));
						i += closeRel + 2;
						continue;
					}
				}
			}
			if (i + 1 < len) {
				const auto next = view[i + 1];
				if (next.isLetter()
					|| next == QChar('/')
					|| next == QChar('!')
					|| next == QChar('?')) {
					return decodeWithTextDocument();
				}
			}
		} else if (ch == QChar('&')) {
			const auto remaining = len - i - 1;
			const auto semiRel = view.mid(
				i + 1,
				std::min(remaining, decltype(len)(kMaxEntitySearchLen))
			).indexOf(QChar(';'));
			if (semiRel != -1) {
				const auto semi = i + 1 + semiRel;
				const auto entity = view.mid(i + 1, semiRel);
				if (entity == QLatin1String("amp")) {
					result.append(QChar('&'));
					i = semi + 1;
					continue;
				} else if (entity == QLatin1String("lt")) {
					result.append(QChar('<'));
					i = semi + 1;
					continue;
				} else if (entity == QLatin1String("gt")) {
					result.append(QChar('>'));
					i = semi + 1;
					continue;
				} else if (entity == QLatin1String("quot")) {
					result.append(QChar('"'));
					i = semi + 1;
					continue;
				} else if (entity == QLatin1String("apos")) {
					result.append(QChar('\''));
					i = semi + 1;
					continue;
				} else if (entity.startsWith(QChar('#'))) {
					auto codePoint = uint32(0);
					const auto parsed = (entity.size() > 2
						&& (entity[1] == QChar('x') || entity[1] == QChar('X')))
						? parseNumericEntityDigits(entity.mid(2), 16, codePoint)
						: parseNumericEntityDigits(entity.mid(1), 10, codePoint);
					const auto safeFastCodePoint = parsed
						&& ((codePoint >= 0x20u && codePoint <= 0x7Eu)
							|| (codePoint >= 0xA1u && codePoint <= 0xD7FFu)
							|| (codePoint >= 0xE000u && codePoint <= 0x10FFFFu));
					if (safeFastCodePoint) {
						if (codePoint <= 0xFFFFu) {
							result.append(QChar(ushort(codePoint)));
						} else {
							result.append(QChar(QChar::highSurrogate(codePoint)));
							result.append(QChar(QChar::lowSurrogate(codePoint)));
						}
						i = semi + 1;
						continue;
					}
					return decodeWithTextDocument();
				} else if (!entity.isEmpty() && isAsciiAlpha(entity[0])) {
					auto allAlphaNum = true;
					for (const auto ec : entity) {
						if (!isAsciiAlphaNum(ec)) {
							allAlphaNum = false;
							break;
						}
					}
					if (allAlphaNum) {
						return decodeWithTextDocument();
					}
				}
			}
		}
		result.append(ch);
		++i;
	}
	return result;
}

QStringList collectStrings(const QJsonValue &value) {
	QStringList result;
	if (value.isString()) {
		result.push_back(value.toString());
		return result;
	}
	if (value.isArray()) {
		const auto arr = value.toArray();
		for (const auto &item : arr) {
			result.append(collectStrings(item));
		}
		return result;
	}
	if (value.isObject()) {
		const auto obj = value.toObject();
		if (obj.contains(u"text"_q)) {
			result.append(collectStrings(obj.value(u"text"_q)));
		}
		if (obj.contains(u"trans"_q)) {
			result.append(collectStrings(obj.value(u"trans"_q)));
		}
	}
	return result;
}

} // namespace

GoogleTranslator &GoogleTranslator::instance() {
	static GoogleTranslator inst;
	return inst;
}

GoogleTranslator::GoogleTranslator(QObject *parent)
	: MultiThreadTranslator(parent) {
}

QPointer<QNetworkReply> GoogleTranslator::startSingleTranslation(
	const MultiThreadArgs &args
) {
	const auto &text = args.parsedData.text;
	const auto &fromLang = args.parsedData.fromLang;
	const auto &toLang = args.parsedData.toLang;
	const auto onSuccess = args.onSuccess;
	const auto onFail = args.onFail;

	if (text.empty() || toLang.isEmpty()) {
		if (onFail) onFail();
		return nullptr;
	}

	const auto from = fromLang.trimmed().isEmpty()
		? u"auto"_q
		: fromLang.trimmed();
	const auto to = toLang.trimmed();

	const auto useIdHtml = shouldWrapInHtml() && !text.entities.empty();
	const auto encoded = useIdHtml
		? Html::encodeForTranslation(text, Html::MarkupFormat::IdHtml)
		: Html::encodeForTranslation(text, Html::MarkupFormat::Plain);

	auto preparedText = encoded.encoded;
	preparedText.replace(u"\r\n"_q, u"<br>"_q);
	preparedText.replace(u"\n"_q, u"<br>"_q);

	QJsonArray requestRoot;
	QJsonArray requestPayload;
	QJsonArray requestText;
	requestText.append(preparedText);
	requestPayload.append(requestText);
	requestPayload.append(from);
	requestPayload.append(to);
	requestRoot.append(requestPayload);
	requestRoot.append(u"wt_lib"_q);
	const auto body = QJsonDocument(requestRoot).toJson(QJsonDocument::Compact);

	QNetworkRequest req(QUrl(QString::fromLatin1(kGoogleTranslateUrl)));
	const auto userAgent = randomDesktopUserAgent();
	req.setHeader(QNetworkRequest::UserAgentHeader, userAgent);
	req.setHeader(
		QNetworkRequest::ContentTypeHeader,
		QString::fromLatin1(kGoogleContentType));
	req.setRawHeader(
		QByteArrayLiteral("Accept"),
		QByteArrayLiteral("application/json"));
	req.setRawHeader(
		QByteArrayLiteral("X-Goog-Api-Key"),
		QByteArray(kGoogleDefaultApiKey));

	applyAppProxy(_nam);
	QPointer<QNetworkReply> reply = _nam.post(req, body);

	auto timer = new QTimer(reply);
	timer->setSingleShot(true);
	timer->setInterval(15000);
	QObject::connect(
		timer,
		&QTimer::timeout,
		reply,
		[reply] {
			if (!reply) {
				return;
			}
			if (reply->isRunning()) {
				reply->abort();
			}
		});
	timer->start();

	QObject::connect(
		reply,
		&QNetworkReply::finished,
		reply,
		[reply, onSuccess, onFail, timer, useIdHtml, encoded] {
			if (!reply) {
				return;
			}
			timer->stop();
			const auto guard = std::unique_ptr<
				QNetworkReply,
				void(*)(QNetworkReply*)>(
					reply,
					[](QNetworkReply *r) { r->deleteLater(); });
			if (reply->error() != QNetworkReply::NoError) {
				if (onFail) {
					onFail();
				}
				return;
			}
			const auto body = reply->readAll();
			QJsonParseError parseError{};
			const auto doc = QJsonDocument::fromJson(body, &parseError);
			if (parseError.error != QJsonParseError::NoError || !doc.isArray()) {
				if (onFail) {
					onFail();
				}
				return;
			}
			const auto root = doc.array();
			if (root.isEmpty()) {
				if (onFail) {
					onFail();
				}
				return;
			}
			const auto translatedItems = collectStrings(root.at(0));
			const auto textOutCombined = translatedItems.join(u" "_q);
			if (textOutCombined.trimmed().isEmpty()) {
				if (onFail) {
					onFail();
				}
				return;
			}
			if (useIdHtml) {
				const auto decoded = Html::decodeFromTranslation(
					textOutCombined,
					encoded);
				if (decoded.text.trimmed().isEmpty()) {
					if (onFail) {
						onFail();
					}
					return;
				}
				if (onSuccess) {
					onSuccess(decoded);
				}
				return;
			}
			const auto decodedText = decodeHtmlEntities(textOutCombined);
			if (decodedText.trimmed().isEmpty()) {
				if (onFail) {
					onFail();
				}
				return;
			}
			if (onSuccess) {
				onSuccess(shouldWrapInHtml()
					? Html::decodeFromTranslation(decodedText, encoded)
					: TextWithEntities{ decodedText });
			}
		});

	return reply;
}

} // namespace Ayu::Translator
