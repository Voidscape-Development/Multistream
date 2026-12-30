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
	enum Platform { Kick = 1, YouTube, Twitter, Unknown, Twitch, Vimeo, TikTok, Facebook, Record };
	static Platform getPlatformFromEndpoint(const QString &endpoint);
	static QIcon getPlatformIcon(Platform platform);
	static QIcon getPlatformIconFromEndpoint(const QString &endpoint)
	{
		return getPlatformIcon(getPlatformFromEndpoint(endpoint));
	}
	// Platform of an output, a recording when its type says so
	static Platform getPlatform(obs_data_t *output)
	{
		return isRecord(output) ? Record
					: getPlatformFromEndpoint(QString::fromUtf8(obs_data_get_string(output, "stream_server")));
	}
	static bool isRecord(obs_data_t *output) { return strcmp(obs_data_get_string(output, "type"), "record") == 0; }
};
