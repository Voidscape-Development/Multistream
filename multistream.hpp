#pragma once

#include "config-dialog.hpp"
#include "obs-websocket-api.h"
#include <obs.h>
#include <obs-frontend-api.h>
#include <QFrame>
#include <QPointer>
#include <QPushButton>
#include <QString>
#include <QTimer>
#include <QVBoxLayout>

class OBSBasicSettings;

class MultistreamDock : public QFrame {
	Q_OBJECT

private:
	OBSBasicSettings *configDialog = nullptr;

	obs_data_t *current_config = nullptr;

	QVBoxLayout *mainLayout = nullptr;
	QVBoxLayout *mainCanvasLayout = nullptr;
	QVBoxLayout *mainCanvasOutputLayout = nullptr;
	QVBoxLayout *verticalCanvasLayout = nullptr;
	QVBoxLayout *verticalCanvasOutputLayout = nullptr;
	QPushButton *mainStreamButton = nullptr;
	QPushButton *configButton = nullptr;
	QLabel *mainPlatformIconLabel = nullptr;
	QString mainPlatformUrl;

	QTimer videoCheckTimer;
	video_t *mainVideo = nullptr;

	typedef std::pair<std::string, std::string> EncoderKeys; // video, audio
	std::vector<std::tuple<std::string, obs_output_t *, QPointer<QPushButton>, EncoderKeys>> outputs;
	obs_data_array_t *vertical_outputs = nullptr;
	bool exiting = false;

	obs_websocket_vendor vendor = nullptr;

	void LoadSettingsFile();
	void LoadSettings();
	void LoadOutput(obs_data_t *data, bool vertical);
	void SaveSettings();

	bool StartOutput(obs_data_t *settings, QPushButton *streamButton);
	void DestroyOutput(obs_output_t *output);
	void OutputStateChanged(obs_output_t *output, bool started);
	bool ConfirmStream(bool start);

	void outputButtonStyle(QPushButton *button);
	void setButtonChecked(QPushButton *button, bool checked);

	void storeMainStreamEncoders();

	QIcon streamActiveIcon = QIcon(":/multistream/media/streaming.svg");
	QIcon streamInactiveIcon = QIcon(":/multistream/media/stream.svg");

	static void frontend_event(enum obs_frontend_event event, void *private_data);

	static void OutputSignal(void *data, calldata_t *calldata, bool started);
	static void stream_output_stop(void *data, calldata_t *calldata);
	static void stream_output_start(void *data, calldata_t *calldata);

	static void vendor_request_version(obs_data_t *request_data, obs_data_t *response_data, void *self);
	static void vendor_request_get_outputs(obs_data_t *request_data, obs_data_t *response_data, void *self);
	static void vendor_request_start_output(obs_data_t *request_data, obs_data_t *response_data, void *self);
	static void vendor_request_stop_output(obs_data_t *request_data, obs_data_t *response_data, void *self);

public:
	MultistreamDock(QWidget *parent = nullptr);
	~MultistreamDock();
	void LoadVerticalOutputs(bool firstLoad = true);
	void LoadWebsocket();
};
