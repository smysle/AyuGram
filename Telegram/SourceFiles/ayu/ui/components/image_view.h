// This is the source code of AyuGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#pragma once

#include "base/timer.h"
#include "ui/effects/animations.h"
#include "ui/rp_widget.h"

class ImageView : public Ui::RpWidget
{
public:
	ImageView(QWidget *parent);

	void setImage(const QImage &image);
	QImage getImage() const;

protected:
	void paintEvent(QPaintEvent *e) override;
	void mousePressEvent(QMouseEvent *e) override;

private:
	void applyImage(QImage nextImage);

	QImage image;
	QImage prevImage;
	QImage _pendingImage;
	QImage _prevBlend;
	QImage _currBlend;
	QImage _blendFrame;

	base::Timer _pendingSetTimer;
	Ui::Animations::Simple animation;

};
