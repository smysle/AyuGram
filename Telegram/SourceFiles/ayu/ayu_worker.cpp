// This is the source code of AyuGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#include "ayu/ayu_worker.h"

#include "apiwrap.h"
#include "ayu/ayu_settings.h"
#include "base/algorithm.h"
#include "base/timer.h"
#include "base/unixtime.h"
#include "core/application.h"
#include "data/data_user.h"
#include "main/main_account.h"
#include "main/main_domain.h"
#include "main/main_session.h"
#include "mtproto/mtproto_response.h"

#include <QtCore/QCoreApplication>
#include <algorithm>
#include <limits>
#include <memory>
#include <unordered_map>

namespace AyuWorker {
namespace {

constexpr auto kOfflineDelay = crl::time(3000);
constexpr auto kRetryBaseDelay = crl::time(3000);
constexpr auto kRetryMaxDelay = crl::time(60000);
constexpr auto kMaxTimerDelay = crl::time(std::numeric_limits<int>::max());
constexpr auto kMaxRetryCount = 5;

struct SessionState {
	crl::time dueAt = 0;
	crl::time floodWaitUntil = 0;
	uint64 requestGeneration = 0;
	mtpRequestId requestId = 0;
	int retryCount = 0;
	bool pending = false;
	bool inFlight = false;
};

std::unordered_map<Main::Session*, SessionState> state;
std::unique_ptr<base::Timer> timer;
bool lateInitialized = false;

void runOnce();
void scheduleNext();

[[nodiscard]] crl::time effectiveDueAt(const SessionState &entry) {
	return std::max(entry.dueAt, entry.floodWaitUntil);
}

[[nodiscard]] bool isRetryableError(const MTP::Error &error) {
	if (error.code() == 0 || MTP::IsTemporaryError(error)) {
		return true;
	}
	const auto &type = error.type();
	return (type == u"MSG_WAIT_TIMEOUT"_q)
		|| (type == u"MSG_WAIT_FAILED"_q);
}

[[nodiscard]] crl::time parseFloodWaitDelay(const MTP::Error &error) {
	if (!MTP::IsFloodError(error)) {
		return 0;
	}
	const auto &type = error.type();
	const auto sep = type.lastIndexOf(QChar('_'));
	if (sep == -1) {
		return 0;
	}
	auto ok = false;
	const auto seconds = type.mid(sep + 1).toLongLong(&ok);
	if (!ok || seconds <= 0) {
		return 0;
	}
	constexpr auto kMaxSafeSeconds = (std::numeric_limits<crl::time>::max() / 1000) - 1;
	const auto clamped = std::min(crl::time(seconds), kMaxSafeSeconds);
	return (clamped + 1) * 1000;
}

[[nodiscard]] crl::time retryDelay(int retryCount, crl::time floodDelay) {
	const auto shift = std::min(retryCount, 5);
	const auto delay = std::min(kRetryBaseDelay << shift, kRetryMaxDelay);
	return std::max(delay, floodDelay);
}

base::Timer *ensureTimer() {
	if (Core::Quitting() || !QCoreApplication::instance()) {
		return nullptr;
	}
	if (!timer) {
		timer = std::make_unique<base::Timer>([] {
			runOnce();
		});
	}
	return timer.get();
}

SessionState &ensureSessionState(not_null<Main::Session*> session) {
	const auto raw = session.get();
	const auto it = state.find(raw);
	if (it != state.end()) {
		return it->second;
	}
	auto &entry = state.emplace(raw, SessionState{}).first->second;
	session->lifetime().add([raw] {
		if (state.erase(raw) > 0) {
			scheduleNext();
		}
	});
	return entry;
}

void cancelSessionWork(not_null<Main::Session*> session) {
	const auto it = state.find(session.get());
	if (it == state.end()) {
		return;
	}
	const auto id = base::take(it->second.requestId);
	++it->second.requestGeneration;
	it->second.inFlight = false;
	it->second.pending = false;
	it->second.retryCount = 0;
	if (id) {
		session->api().request(id).cancel();
	}
}

void scheduleNext() {
	if (Core::Quitting()) {
		return;
	}
	auto hasDue = false;
	auto earliest = std::numeric_limits<crl::time>::max();
	for (const auto &[session, entry] : state) {
		if (entry.pending && !entry.inFlight) {
			hasDue = true;
			earliest = std::min(earliest, effectiveDueAt(entry));
		}
	}
	if (!hasDue) {
		if (timer) {
			timer->cancel();
		}
		return;
	}
	if (const auto t = ensureTimer()) {
		const auto now = crl::now();
		const auto delay = (earliest > now)
			? std::min(earliest - now, kMaxTimerDelay)
			: crl::time(0);
		t->callOnce(delay);
	}
}

void lateInit(crl::time now) {
	lateInitialized = true;
	for (const auto &[index, account] : Core::App().domain().accounts()) {
		if (account) {
			if (const auto session = account->maybeSession()) {
				const auto &ghost = AyuSettings::ghost(session);
				if (ghost.sendOfflinePacketAfterOnline()) {
					auto &entry = ensureSessionState(session);
					entry.pending = true;
					entry.dueAt = now;
					entry.retryCount = 0;
				}
			}
		}
	}
}

void runOnce() {
	if (Core::Quitting()) {
		return;
	}
	if (!Core::IsAppLaunched() || !Core::App().domain().started()) {
		if (const auto t = ensureTimer()) {
			t->callOnce(kOfflineDelay);
		}
		return;
	}

	const auto now = crl::now();
	if (!lateInitialized) {
		lateInit(now);
	}

	const auto unixNow = base::unixtime::now();

	for (const auto &[index, account] : Core::App().domain().accounts()) {
		if (!account) {
			continue;
		}
		const auto session = account->maybeSession();
		if (!session) {
			continue;
		}

		const auto &ghost = AyuSettings::ghost(session);
		if (!ghost.sendOfflinePacketAfterOnline()) {
			cancelSessionWork(session);
			continue;
		}

		const auto isOnline = session->user()->lastseen().isOnline(unixNow);
		const auto it = state.find(session);
		const auto existed = (it != state.end());
		if (!existed && !isOnline) {
			continue;
		}
		auto &entry = existed ? it->second : ensureSessionState(session);
		if (!existed) {
			entry.pending = true;
			entry.dueAt = now;
		}
		if (entry.inFlight) {
			continue;
		}
		if (!entry.pending && (!isOnline || entry.retryCount >= kMaxRetryCount)) {
			continue;
		}
		if (effectiveDueAt(entry) > now) {
			entry.pending = true;
			continue;
		}

		const auto raw = session;
		const auto token = ++entry.requestGeneration;
		entry.pending = false;
		entry.inFlight = true;
		entry.requestId = 0;

		const auto requestId = session->api().request(MTPaccount_UpdateStatus(
			MTP_bool(true)
		)).done([raw, token](const MTPBool &, mtpRequestId completedId) {
			const auto it = state.find(raw);
			if (it == state.end()
				|| it->second.requestGeneration != token
				|| (it->second.requestId && it->second.requestId != completedId)) {
				return;
			}
			it->second.inFlight = false;
			it->second.requestId = 0;
			it->second.retryCount = 0;
			it->second.floodWaitUntil = 0;
			if (it->second.pending) {
				scheduleNext();
			}
		}).fail([raw, token](const MTP::Error &error, mtpRequestId failedId) {
			const auto it = state.find(raw);
			if (it == state.end()
				|| it->second.requestGeneration != token
				|| (it->second.requestId && it->second.requestId != failedId)) {
				return;
			}
			it->second.inFlight = false;
			it->second.requestId = 0;
			const auto failNow = crl::now();
			const auto floodDelay = parseFloodWaitDelay(error);
			if (floodDelay > 0) {
				const auto floodLimit = (failNow > std::numeric_limits<crl::time>::max() - floodDelay)
					? std::numeric_limits<crl::time>::max()
					: (failNow + floodDelay);
				it->second.floodWaitUntil = std::max(it->second.floodWaitUntil, floodLimit);
			}
			if (!AyuSettings::ghost(raw).sendOfflinePacketAfterOnline()) {
				it->second.pending = false;
				it->second.retryCount = 0;
				scheduleNext();
				return;
			}
			if (isRetryableError(error) && it->second.retryCount < kMaxRetryCount) {
				const auto delay = retryDelay(it->second.retryCount, floodDelay);
				++it->second.retryCount;
				const auto retryAt = (failNow > std::numeric_limits<crl::time>::max() - delay)
					? std::numeric_limits<crl::time>::max()
					: std::max(failNow + delay, it->second.floodWaitUntil);
				if (!it->second.pending || retryAt < it->second.dueAt) {
					it->second.dueAt = retryAt;
				}
				it->second.dueAt = std::max(it->second.dueAt, it->second.floodWaitUntil);
				it->second.pending = true;
			} else if (!it->second.pending) {
				it->second.retryCount = kMaxRetryCount;
			}
			if (it->second.pending) {
				scheduleNext();
			}
		}).handleAllErrors().send();

		const auto postIt = state.find(raw);
		if (postIt != state.end()
			&& postIt->second.requestGeneration == token
			&& postIt->second.inFlight) {
			postIt->second.requestId = requestId;
		}

		DEBUG_LOG(("[AyuGram] Sent offline for account with id %1").arg(
			session->userId().bare));
	}

	scheduleNext();
}

} // namespace

void markAsOnline(not_null<Main::Session*> session) {
	if (Core::Quitting()) {
		return;
	}
	if (!AyuSettings::ghost(session).sendOfflinePacketAfterOnline()) {
		return;
	}
	auto &entry = ensureSessionState(session);
	entry.pending = true;
	entry.dueAt = std::max(crl::now() + kOfflineDelay, entry.floodWaitUntil);
	entry.retryCount = 0;
	scheduleNext();
}

void scheduleCheck() {
	if (Core::Quitting()) {
		return;
	}
	if (!Core::IsAppLaunched() || !Core::App().domain().started()) {
		if (const auto t = ensureTimer()) {
			t->callOnce(kOfflineDelay);
		}
		return;
	}
	const auto now = crl::now();
	for (const auto &[index, account] : Core::App().domain().accounts()) {
		if (!account) {
			continue;
		}
		const auto session = account->maybeSession();
		if (!session) {
			continue;
		}
		if (AyuSettings::ghost(session).sendOfflinePacketAfterOnline()) {
			auto &entry = ensureSessionState(session);
			const auto desiredDue = entry.pending
				? std::min(entry.dueAt, now + kOfflineDelay)
				: (now + kOfflineDelay);
			entry.dueAt = std::max(desiredDue, entry.floodWaitUntil);
			entry.pending = true;
			entry.retryCount = 0;
		} else {
			cancelSessionWork(session);
		}
	}
	scheduleNext();
}

void initialize() {
	lateInitialized = false;
	if (const auto t = ensureTimer()) {
		t->callOnce(kOfflineDelay);
	}
}

void finish() {
	timer.reset();
	lateInitialized = false;
	for (const auto &[session, entry] : base::take(state)) {
		if (entry.requestId) {
			session->api().request(entry.requestId).cancel();
		}
	}
}

} // namespace AyuWorker
