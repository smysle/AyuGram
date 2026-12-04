// This is the source code of AyuGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#include "ayu/ui/components/image_view.h"

#include "ayu/features/message_shot/message_shot.h"
#include "base/algorithm.h"
#include "ui/painter.h"

#include <algorithm>
#include <cmath>

#include "styles/style_ayu_styles.h"

namespace {

constexpr auto kPendingSetDelay = crl::time(100);
constexpr auto kFadeDuration = crl::time(300);

[[nodiscard]] QImage toPremultiplied(const QImage &src) {
	if (src.isNull() || src.format() == QImage::Format_ARGB32_Premultiplied) {
		return src;
	}
	return src.convertToFormat(QImage::Format_ARGB32_Premultiplied);
}

void blendPremultipliedFrames(
		QImage &dst,
		const QImage &prev,
		const QImage &curr,
		double t,
		int dpr) {
	const auto blendW = std::max(prev.width(), curr.width());
	const auto blendH = std::max(prev.height(), curr.height());
	if (blendW <= 0 || blendH <= 0) {
		dst = QImage();
		return;
	}
	if (dst.size() != QSize(blendW, blendH)
		|| dst.format() != QImage::Format_ARGB32_Premultiplied) {
		dst = QImage(blendW, blendH, QImage::Format_ARGB32_Premultiplied);
		if (dst.isNull()) {
			return;
		}
	}
	if (dst.devicePixelRatio() != dpr) {
		dst.setDevicePixelRatio(dpr);
	}

	const auto w1 = std::clamp(int(std::lround(t * 256.0)), 0, 256);
	const auto w0 = 256 - w1;
	const auto sameSize = (prev.size() == curr.size());

	if (sameSize) {
		const auto rowBytes = blendW * 4;
		for (int y = 0; y < blendH; ++y) {
			auto *out = dst.scanLine(y);
			const auto *p = prev.constScanLine(y);
			const auto *q = curr.constScanLine(y);
			for (int i = 0; i < rowBytes; ++i) {
				out[i] = uchar((p[i] * w0 + q[i] * w1 + 128) >> 8);
			}
		}
		return;
	}

	const auto prevLeft = (blendW - prev.width()) / 2;
	const auto prevTop = (blendH - prev.height()) / 2;
	const auto currLeft = (blendW - curr.width()) / 2;
	const auto currTop = (blendH - curr.height()) / 2;

	for (int y = 0; y < blendH; ++y) {
		auto *outRow = dst.scanLine(y);
		const auto *pRow = (y >= prevTop && y < prevTop + prev.height())
			? prev.constScanLine(y - prevTop)
			: nullptr;
		const auto *qRow = (y >= currTop && y < currTop + curr.height())
			? curr.constScanLine(y - currTop)
			: nullptr;
		for (int x = 0; x < blendW; ++x) {
			const auto px = x - prevLeft;
			const auto qx = x - currLeft;
			const auto hasP = pRow && px >= 0 && px < prev.width();
			const auto hasQ = qRow && qx >= 0 && qx < curr.width();
			auto *out = outRow + x * 4;
			if (hasP && hasQ) {
				const auto *p = pRow + px * 4;
				const auto *q = qRow + qx * 4;
				for (int c = 0; c < 4; ++c) {
					out[c] = uchar((p[c] * w0 + q[c] * w1 + 128) >> 8);
				}
			} else if (hasP) {
				const auto *p = pRow + px * 4;
				for (int c = 0; c < 4; ++c) {
					out[c] = uchar((p[c] * w0 + 128) >> 8);
				}
			} else if (hasQ) {
				const auto *q = qRow + qx * 4;
				for (int c = 0; c < 4; ++c) {
					out[c] = uchar((q[c] * w1 + 128) >> 8);
				}
			} else {
				out[0] = 0;
				out[1] = 0;
				out[2] = 0;
				out[3] = 0;
			}
		}
	}
}

} // namespace

ImageView::ImageView(QWidget *parent)
: RpWidget(parent)
, _pendingSetTimer([=] {
	applyImage(base::take(_pendingImage));
}) {
}

void ImageView::setImage(const QImage &nextImage) {
	if (this->image.isNull() && !_pendingSetTimer.isActive()) {
		applyImage(nextImage);
		return;
	}

	_pendingImage = nextImage;
	_pendingSetTimer.callOnce(kPendingSetDelay);
}

void ImageView::applyImage(QImage nextImage) {
	if (this->image.cacheKey() == nextImage.cacheKey()
		&& this->image == nextImage) {
		return;
	}

	this->prevImage = std::move(this->image);
	this->image = std::move(nextImage);

	const auto size = this->image.size() / style::DevicePixelRatio();
	setMinimumSize(size.grownBy(st::imageViewInnerPadding));

	if (this->animation.animating()) {
		this->animation.stop();
	}
	_prevBlend = QImage();
	_currBlend = QImage();
	_blendFrame = QImage();

	if (this->prevImage.isNull() || anim::Disabled()) {
		this->prevImage = QImage();
		update();
		return;
	}

	if (!this->image.isNull()) {
		_prevBlend = toPremultiplied(this->prevImage);
		_currBlend = toPremultiplied(this->image);
	}

	this->animation.start(
		[=] {
			if (!this->animation.animating()) {
				this->prevImage = QImage();
				_prevBlend = QImage();
				_currBlend = QImage();
				_blendFrame = QImage();
			}
			update();
		},
		0.0,
		1.0,
		kFadeDuration,
		anim::easeInCubic);
}

QImage ImageView::getImage() const {
	return _pendingSetTimer.isActive() ? _pendingImage : image;
}

void ImageView::paintEvent(QPaintEvent *e) {
	Painter p(this);

	const auto brush = QBrush(AyuFeatures::MessageShot::makeDefaultBackgroundColor());

	QPainterPath path;
	path.addRoundedRect(rect(), st::roundRadiusLarge, st::roundRadiusLarge);

	{
		auto hq = PainterHighQualityEnabler(p);
		p.fillPath(path, brush);
	}

	const auto realRect = rect().marginsRemoved(st::imageViewInnerPadding);
	const auto dpr = style::DevicePixelRatio();
	const auto targetRect = [&](const QImage &img) {
		const auto w = img.width() / dpr;
		const auto h = img.height() / dpr;
		return QRect(
			realRect.x() + (realRect.width() - w) / 2,
			realRect.y() + (realRect.height() - h) / 2,
			w,
			h);
	};
	const auto drawImage = [&](const QImage &img) {
		const auto dest = targetRect(img);
		if (!realRect.contains(dest)) {
			p.setClipPath(path);
		}
		p.drawImage(dest, img);
	};

	const auto t = animation.value(1.0);
	if (!_prevBlend.isNull() && !_currBlend.isNull() && t > 0.0 && t < 1.0) {
		blendPremultipliedFrames(_blendFrame, _prevBlend, _currBlend, t, dpr);
		if (!_blendFrame.isNull()) {
			drawImage(_blendFrame);
			return;
		}
	}

	if (!prevImage.isNull() && t < 1.0) {
		p.setOpacity(1.0 - t);
		drawImage(prevImage);
		p.setOpacity(1.0);
	}

	if (!image.isNull() && (prevImage.isNull() || t > 0.0)) {
		if (!prevImage.isNull() && t < 1.0) {
			p.setOpacity(t);
		}
		drawImage(image);
		p.setOpacity(1.0);
	}
}

void ImageView::mousePressEvent(QMouseEvent *e) {
}
