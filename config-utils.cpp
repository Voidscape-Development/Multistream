#include "config-utils.hpp"

#include <QPushButton>
#include <QString>
#include <QFormLayout>
#include <QGroupBox>
#include <QComboBox>
#include <QAbstractButton>
#include <QWidget>
#include <QIcon>
#include <QToolButton>

#include "obs.h"
#include "obs-module.h"
#include "obs-frontend-api.h"
#include <util/dstr.h>

// Generate settings groupbox
QGroupBox *ConfigUtils::generateSettingsGroupBox(QString headingText)
{
	auto group = headingText == nullptr ? new QGroupBox : new QGroupBox(headingText);
	//	group->setProperty("altColor", QVariant(true));

	return group;
}

// Generate menu button
QToolButton *ConfigUtils::generateMenuButton(QString title, QIcon icon)
{
	auto button = new QToolButton;

	button->setText(title);
	button->setIcon(icon);
	button->setIconSize(QSize(32, 32));
	button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
	button->setStyleSheet(
		"min-width: 110px; max-width: 110px; min-height: 90px; max-height: 90px; padding-top: 16px; font-weight: bold;");

	return button;
}

// Platform deciphered from the endpoint
ConfigUtils::Platform ConfigUtils::getPlatformFromEndpoint(const QString &endpoint)
{
	if (endpoint.contains("fa723fc1b171.global-contribute.live-video.net")) {
		return Kick;
	} else if (endpoint.contains(".contribute.live-video.net") || endpoint.contains(".twitch.tv")) {
		return Twitch;
	} else if (endpoint.contains(".youtube.com")) {
		return YouTube;
	} else if (endpoint.contains(".tiktokcdn")) {
		return TikTok;
	} else if (endpoint.contains(".pscp.tv") || endpoint.contains(".live.x.com")) {
		return Twitter;
	} else if (endpoint.contains(".facebook.com") || endpoint.contains(".fbcdn.net")) {
		return Facebook;
	} else if (endpoint.contains(".vimeo.com")) {
		return Vimeo;
	}
	return Unknown;
}

QIcon ConfigUtils::getPlatformIcon(Platform platform)
{
	static const char *names[] = {"",       "kick",  "youtube", "twitter",  "unknown",
				      "twitch", "vimeo", "tiktok",  "facebook", "record"};
	return QIcon(QString(":/multistream/media/%1.svg").arg(names[platform]));
}
