#pragma once

#include <QPushButton>
#include <QComboBox>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QWidget>
#include <QGroupBox>
#include <QIcon>
#include <QString>
#include <QToolButton>
#include "obs.h"

class ConfigUtils {
public:
	// UI generation
	static QGroupBox *generateSettingsGroupBox(QString headingText);
	static QToolButton *generateMenuButton(QString title, QIcon icon);

	// Streaming platforms, numbered as their pages in the output wizard
	enum Platform { Kick = 1, YouTube, Twitter, Unknown, Twitch, Vimeo, TikTok, Facebook };
	static Platform getPlatformFromEndpoint(const QString &endpoint);
	static QIcon getPlatformIcon(Platform platform);
	static QIcon getPlatformIconFromEndpoint(const QString &endpoint)
	{
		return getPlatformIcon(getPlatformFromEndpoint(endpoint));
	}
};
