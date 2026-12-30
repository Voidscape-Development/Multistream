#include "config-utils.hpp"
#include "multistream.hpp"
#include "obs-module.h"
#include "version.h"
#include <obs-frontend-api.h>
#include <obs.hpp>
#include <QGroupBox>
#include <QJsonDocument>
#include <QLabel>
#include <QMainWindow>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QVBoxLayout>
#include <util/config-file.h>
#include <util/platform.h>
#include <util/util.hpp>

OBS_DECLARE_MODULE()
OBS_MODULE_AUTHOR("Voidscape Development");
OBS_MODULE_USE_DEFAULT_LOCALE("multistream", "en-US")

static MultistreamDock *multistream_dock = nullptr;

bool obs_module_load(void)
{
	if (obs_get_module("aitum-stream-suite")) {
		blog(LOG_ERROR, "[Multistream] Aitum Stream Suite detected, please uninstall it to use Multistream.");
		return false;
	}
	blog(LOG_INFO, "[Multistream] loaded version %s", PROJECT_VERSION);

	const auto main_window = static_cast<QMainWindow *>(obs_frontend_get_main_window());
	multistream_dock = new MultistreamDock(main_window);
	obs_frontend_add_dock_by_id("MultistreamDock", obs_module_text("Multistream"), multistream_dock);
	return true;
}

void obs_module_post_load()
{
	if (obs_get_module("aitum-stream-suite")) {
		obs_frontend_remove_dock("MultistreamDock");
		if (multistream_dock) {
			multistream_dock->deleteLater();
		}
	} else if (multistream_dock) {
		multistream_dock->LoadVerticalOutputs();
		multistream_dock->LoadWebsocket();
	}
}

void obs_module_unload()
{
	delete multistream_dock;
}

const char *obs_module_name(void)
{
	return obs_module_text("Multistream");
}

void RemoveWidget(QWidget *widget);

void RemoveLayoutItem(QLayoutItem *item)
{
	if (!item) {
		return;
	}
	RemoveWidget(item->widget());
	if (item->layout()) {
		while (QLayoutItem *item2 = item->layout()->takeAt(0)) {
			RemoveLayoutItem(item2);
		}
	}
	delete item;
}

void RemoveWidget(QWidget *widget)
{
	if (!widget) {
		return;
	}
	if (widget->layout()) {
		auto l = widget->layout();
		QLayoutItem *item;
		while (l->count() > 0 && (item = l->takeAt(0))) {
			RemoveLayoutItem(item);
		}
		delete l;
	}
	delete widget;
}

// Output button styling
void MultistreamDock::outputButtonStyle(QPushButton *button)
{
	button->setMinimumHeight(24);

	std::string baseStyles = "min-width: 30px; padding: 2px 10px; border-width: 2px;";

	button->setStyleSheet(QString::fromUtf8(baseStyles + (button->isChecked() ? "background: rgb(0,210,153);" : "")));

	button->setIcon(button->isChecked() ? streamActiveIcon : streamInactiveIcon);
}

void MultistreamDock::setButtonChecked(QPushButton *button, bool checked)
{
	if (button && button->isChecked() != checked) {
		button->setChecked(checked);
		outputButtonStyle(button);
	}
}

// Asks for confirmation when OBS is set to warn before starting or stopping a stream
bool MultistreamDock::ConfirmStream(bool start)
{
	if (!isVisible() || !config_get_bool(obs_frontend_get_user_config(), "BasicWindow",
					     start ? "WarnBeforeStartingStream" : "WarnBeforeStoppingStream")) {
		return true;
	}
	return QMessageBox::question(
		       this, QString::fromUtf8(obs_frontend_get_locale_string(start ? "ConfirmStart.Title" : "ConfirmStop.Title")),
		       QString::fromUtf8(obs_frontend_get_locale_string(start ? "ConfirmStart.Text" : "ConfirmStop.Text")),
		       QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
}

// Common styling things here
auto canvasGroupStyle = QString("padding: 0px 0px 0px 0px;");                          // Main Canvas, Vertical Canvas
auto canvasGroupHeaderStyle = QString("padding: 0px 0px 0px 0px; font-weight: bold;"); // header of each group
auto outputTitleStyle = QString("QLabel{}");                                           // "Built -in stream"
auto outputGroupStyle = QString("background-color: %1; padding: 0px;")
				.arg(QPalette().color(QPalette::ColorRole::Mid).name(QColor::HexRgb)); // wrapper around above

auto outputPlatformIconSize = 24;

MultistreamDock::MultistreamDock(QWidget *parent) : QFrame(parent)
{
	// Main layout
	mainLayout = new QVBoxLayout;
	mainLayout->setContentsMargins(0, 0, 0, 0);
	setLayout(mainLayout);

	auto t = new QWidget;
	auto tl = new QVBoxLayout;
	tl->setSpacing(8); // between canvas groups
	tl->setContentsMargins(0, 0, 0, 0);
	t->setStyleSheet(QString("padding: 0px; margin:0px;"));
	t->setLayout(tl);

	// Group for built in canvas
	auto mainCanvasGroup = new QGroupBox;
	mainCanvasGroup->setStyleSheet(canvasGroupStyle);

	mainCanvasLayout = new QVBoxLayout;
	mainCanvasLayout->setSpacing(4); // between outputs on main canvas

	// Layout for header row
	auto mainCanvasTitleRowLayout = new QHBoxLayout;

	auto mainCanvasLabel = new QLabel(QString::fromUtf8(obs_module_text("MainCanvas")));
	mainCanvasLabel->setStyleSheet(canvasGroupHeaderStyle);
	mainCanvasTitleRowLayout->addWidget(mainCanvasLabel);

	mainCanvasLayout->addLayout(mainCanvasTitleRowLayout);

	// We store the actual outputs here
	mainCanvasOutputLayout = new QVBoxLayout;
	mainCanvasOutputLayout->setSpacing(4); // between outputs on main canvas

	auto mainStreamGroup = new QGroupBox;
	mainStreamGroup->setStyleSheet(outputGroupStyle);

	auto mainStreamLayout = new QVBoxLayout;

	auto l2 = new QHBoxLayout;

	// Label for built in stream
	auto bisHeaderLabel = new QLabel(QString::fromUtf8(obs_module_text("BuiltinStream")));
	bisHeaderLabel->setStyleSheet(outputTitleStyle);

	// blank because we're pulling settings through from bis later
	mainPlatformIconLabel = new QLabel;
	auto platformIcon = ConfigUtils::getPlatformIconFromEndpoint(QString::fromUtf8(""));
	mainPlatformIconLabel->setPixmap(platformIcon.pixmap(outputPlatformIconSize, outputPlatformIconSize));

	l2->addWidget(mainPlatformIconLabel);
	l2->addWidget(bisHeaderLabel, 1);

	mainStreamButton = new QPushButton;
	mainStreamButton->setObjectName(QStringLiteral("canvasStream"));
	mainStreamButton->setIcon(streamInactiveIcon);
	mainStreamButton->setCheckable(true);
	mainStreamButton->setChecked(false);

	outputButtonStyle(mainStreamButton);

	connect(mainStreamButton, &QPushButton::clicked, [this] {
		const bool active = obs_frontend_streaming_active();
		const bool toggle = ConfirmStream(!active);
		if (toggle && active) {
			obs_frontend_streaming_stop();
		} else if (toggle) {
			obs_frontend_streaming_start();
		}
		mainStreamButton->setChecked(active != toggle);
		outputButtonStyle(mainStreamButton);
	});
	//streamButton->setSizePolicy(sp2);
	mainStreamButton->setToolTip(QString::fromUtf8(obs_module_text("Stream")));
	l2->addWidget(mainStreamButton);
	mainStreamLayout->addLayout(l2);

	mainStreamGroup->setLayout(mainStreamLayout);

	mainCanvasOutputLayout->addWidget(mainStreamGroup);

	mainCanvasLayout->addLayout(mainCanvasOutputLayout);
	mainCanvasGroup->setLayout(mainCanvasLayout);

	tl->addWidget(mainCanvasGroup);

	// VERTICAL
	auto verticalCanvasGroup = new QGroupBox;
	verticalCanvasGroup->setStyleSheet(canvasGroupStyle);

	verticalCanvasLayout = new QVBoxLayout;
	verticalCanvasGroup->setLayout(verticalCanvasLayout);
	tl->addWidget(verticalCanvasGroup);

	tl->addStretch(1);

	// Layout for header row
	auto verticalCanvasTitleRowLayout = new QHBoxLayout;

	auto verticalCanvasLabel = new QLabel(QString::fromUtf8(obs_module_text("VerticalCanvas")));
	verticalCanvasLabel->setStyleSheet(canvasGroupHeaderStyle);
	verticalCanvasTitleRowLayout->addWidget(verticalCanvasLabel);

	verticalCanvasLayout->addLayout(verticalCanvasTitleRowLayout);

	// We store the actual outputs here
	verticalCanvasOutputLayout = new QVBoxLayout;
	verticalCanvasOutputLayout->setSpacing(4); // between outputs on vertical canvas

	verticalCanvasLayout->addLayout(verticalCanvasOutputLayout); // Add output layout to parent

	//tl->addWidget(verticalCanvasGroup);
	QScrollArea *scrollArea = new QScrollArea;
	scrollArea->setWidget(t);
	scrollArea->setWidgetResizable(true);
	scrollArea->setLineWidth(0);
	scrollArea->setFrameShape(QFrame::NoFrame);
	scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	mainLayout->addWidget(scrollArea, 1);

	// Bottom Button Row
	auto buttonRow = new QHBoxLayout;
	buttonRow->setContentsMargins(8, 6, 8, 4);
	buttonRow->setSpacing(8);

	// Config Button
	configButton = new QPushButton;
	configButton->setMinimumHeight(30);
	configButton->setProperty("themeID", "configIconSmall");
	configButton->setProperty("class", "icon-gear");
	configButton->setFlat(true);
	configButton->setAutoDefault(false);
	//configButton->setSizePolicy(sp2);
	configButton->setToolTip(QString::fromUtf8(obs_module_text("MultistreamSettings")));
	QPushButton::connect(configButton, &QPushButton::clicked, [this] {
		if (!configDialog) {
			configDialog = new OBSBasicSettings((QMainWindow *)obs_frontend_get_main_window());
		}
		auto settings = obs_data_create();
		if (current_config) {
			obs_data_apply(settings, current_config);
		}
		configDialog->LoadSettings(settings);
		configDialog->LoadVerticalSettings(true);
		configDialog->setResult(QDialog::Rejected);
		if (configDialog->exec() == QDialog::Accepted) {
			if (current_config) {
				obs_data_apply(current_config, settings);
				obs_data_release(settings);
				SaveSettings();
				LoadSettings();
				configDialog->SaveVerticalSettings();
				LoadVerticalOutputs();
			} else {
				current_config = settings;
			}
		} else {
			obs_data_release(settings);
		}
	});

	buttonRow->addWidget(configButton);
	buttonRow->addStretch(1);

	mainLayout->addLayout(buttonRow);

	obs_frontend_add_event_callback(frontend_event, this);

	mainVideo = obs_get_video();
	connect(&videoCheckTimer, &QTimer::timeout, [this] {
		if (exiting) {
			return;
		}
		if (obs_get_video() != mainVideo) {
			mainVideo = obs_get_video();
			for (auto &o : outputs) {
				auto venc = obs_output_get_video_encoder(std::get<obs_output_t *>(o));
				if (venc && !obs_encoder_active(venc)) {
					obs_encoder_set_video(venc, mainVideo);
				}
			}
		}
		if (!isVisible()) { // the rest only refreshes what the dock shows
			return;
		}

		auto service = obs_frontend_get_streaming_service();
		auto url = QString::fromUtf8(service ? obs_service_get_connect_info(service, OBS_SERVICE_CONNECT_INFO_SERVER_URL)
						     : "");
		if (url != mainPlatformUrl) {
			mainPlatformUrl = url;
			mainPlatformIconLabel->setPixmap(ConfigUtils::getPlatformIconFromEndpoint(url).pixmap(
				outputPlatformIconSize, outputPlatformIconSize));
		}

		setButtonChecked(mainStreamButton, obs_frontend_streaming_active());
		for (auto &o : outputs) {
			setButtonChecked(std::get<QPointer<QPushButton>>(o), obs_output_active(std::get<obs_output_t *>(o)));
		}
		auto ph = obs_get_proc_handler();
		for (int i = 0; i < verticalCanvasOutputLayout->count(); i++) {
			auto streamGroup = verticalCanvasOutputLayout->itemAt(i)->widget();
			if (!streamGroup || streamGroup->objectName().isEmpty()) {
				continue;
			}
			struct calldata cd;
			calldata_init(&cd);
			calldata_set_string(&cd, "name", streamGroup->objectName().toUtf8().constData());
			proc_handler_call(ph, "vertical_get_stream_output", &cd);
			OBSOutputAutoRelease output = (obs_output_t *)calldata_ptr(&cd, "output");
			calldata_free(&cd);
			setButtonChecked(streamGroup->findChild<QPushButton *>(), obs_output_active(output));
		}
	});
	videoCheckTimer.start(500);
	LoadSettingsFile();
}

// Detaches an output from the dock, stops it and releases it together with its service
void MultistreamDock::DestroyOutput(obs_output_t *output)
{
	signal_handler_t *signal = obs_output_get_signal_handler(output);
	signal_handler_disconnect(signal, "start", stream_output_start, this);
	signal_handler_disconnect(signal, "stop", stream_output_stop, this);
	auto service = obs_output_get_service(output);
	if (obs_output_active(output)) {
		obs_output_force_stop(output);
	}
	obs_output_release(output);
	obs_service_release(service);
}

MultistreamDock::~MultistreamDock()
{
	if (vendor && obs_get_module("obs-websocket")) {
		obs_websocket_vendor_unregister_request(vendor, "version");
		obs_websocket_vendor_unregister_request(vendor, "get_outputs");
		obs_websocket_vendor_unregister_request(vendor, "start_output");
		obs_websocket_vendor_unregister_request(vendor, "stop_output");
		vendor = nullptr;
	}
	videoCheckTimer.stop();
	for (auto &o : outputs) {
		DestroyOutput(std::get<obs_output_t *>(o));
	}
	outputs.clear();
	obs_data_array_release(vertical_outputs);
	obs_data_release(current_config);
	obs_frontend_remove_event_callback(frontend_event, this);
	multistream_dock = nullptr;
}

void MultistreamDock::frontend_event(enum obs_frontend_event event, void *private_data)
{
	auto md = (MultistreamDock *)private_data;
	if (event == OBS_FRONTEND_EVENT_FINISHED_LOADING) {
		md->LoadSettingsFile();
		md->LoadVerticalOutputs();
	} else if (event == OBS_FRONTEND_EVENT_PROFILE_CHANGED) {
		md->LoadSettingsFile();
	} else if (event == OBS_FRONTEND_EVENT_PROFILE_CHANGING || event == OBS_FRONTEND_EVENT_PROFILE_RENAMED) {
		md->SaveSettings();
	} else if (event == OBS_FRONTEND_EVENT_EXIT) {
		md->SaveSettings();
		md->exiting = true;
	} else if (event == OBS_FRONTEND_EVENT_STREAMING_STARTING || event == OBS_FRONTEND_EVENT_STREAMING_STARTED) {
		md->mainStreamButton->setChecked(true);
		md->outputButtonStyle(md->mainStreamButton);
		md->mainStreamButton->setIcon(md->streamActiveIcon);
		md->storeMainStreamEncoders();
	} else if (event == OBS_FRONTEND_EVENT_STREAMING_STOPPING || event == OBS_FRONTEND_EVENT_STREAMING_STOPPED) {
		md->mainStreamButton->setChecked(false);
		md->outputButtonStyle(md->mainStreamButton);
	}
}

// Reads the settings file; while there is none, the one of the plugin this one was forked from is read instead
static obs_data_t *LoadConfigFile(const char *path)
{
	obs_data_t *config = obs_data_create_from_json_file_safe(path, "bak");
	std::string legacy = path;
	const auto pos = legacy.rfind("multistream");
	if (!config && pos != std::string::npos) {
		config = obs_data_create_from_json_file_safe(legacy.insert(pos, "aitum-").c_str(), "bak");
	}
	return config;
}

void MultistreamDock::LoadSettingsFile()
{
	char *profile = obs_frontend_get_current_profile();
	if (current_config && strcmp(obs_data_get_string(current_config, "name"), profile) == 0) {
		bfree(profile);
		return;
	}
	const char *duplicate = nullptr;
	auto profile_config = obs_frontend_get_profile_config();
	if (profile_config) {
		auto profile_name = config_get_string(profile_config, "Multistream", "ProfileName");
		if (current_config && profile_name && strcmp(obs_data_get_string(current_config, "name"), profile_name) == 0) {
			char **profiles = obs_frontend_get_profiles();
			for (size_t i = 0; profiles && profiles[i]; i++) {
				if (strcmp(profiles[i], profile_name) == 0) {
					duplicate = profile_name;
				}
			}
			bfree(profiles);
			if (!duplicate) {
				obs_data_set_string(current_config, "name", profile);
				blog(LOG_INFO, "[Multistream] rename profile '%s' to '%s'", profile_name, profile);
				bfree(profile);
				return;
			}
		}
		if (!duplicate && (!profile_name || strcmp(profile_name, profile) != 0)) {
			config_set_string(profile_config, "Multistream", "ProfileName", profile);
			config_save(profile_config);
		}
	}

	obs_data_release(current_config);
	current_config = nullptr;
	char *path = obs_module_config_path("config.json");
	if (!path) {
		bfree(profile);
		return;
	}
	obs_data_t *config = LoadConfigFile(path);
	bfree(path);
	if (!config) {
		config = obs_data_create();
		blog(LOG_WARNING, "[Multistream] No configuration file loaded");
	} else {
		blog(LOG_INFO, "[Multistream] Loaded configuration file");
	}

	auto profiles = obs_data_get_array(config, "profiles");
	auto pc = obs_data_array_count(profiles);
	obs_data_t *pd = nullptr;
	for (size_t i = 0; i < pc; i++) {
		obs_data_t *t = obs_data_array_item(profiles, i);
		if (!t) {
			continue;
		}
		auto name = obs_data_get_string(t, "name");
		if (strcmp(profile, name) == 0) {
			pd = t;
			break;
		}
		if (duplicate && strcmp(duplicate, name) == 0) {
			pd = obs_data_create();
			obs_data_apply(pd, t);
			obs_data_release(t);
			obs_data_set_string(pd, "name", profile);
			obs_data_array_push_back(profiles, pd);
			blog(LOG_INFO, "[Multistream] duplicate profile '%s' to '%s'", duplicate, profile);
			break;
		}
		obs_data_release(t);
	}
	obs_data_array_release(profiles);

	obs_data_release(config);
	if (!pd) {
		current_config = obs_data_create();
		obs_data_set_string(current_config, "name", profile);
		bfree(profile);
		blog(LOG_INFO, "[Multistream] profile not found");
		LoadSettings();
		return;
	}
	bfree(profile);
	current_config = pd;
	LoadSettings();
}

void MultistreamDock::LoadSettings()
{

	auto outputs2 = obs_data_get_array(current_config, "outputs");
	int idx = 1;
	while (auto item = mainCanvasOutputLayout->itemAt(idx)) {
		auto streamGroup = item->widget();
		mainCanvasOutputLayout->removeWidget(streamGroup);
		RemoveWidget(streamGroup);
	}

	obs_data_array_enum(
		outputs2,
		[](obs_data_t *data2, void *param) {
			auto d = (MultistreamDock *)param;
			d->LoadOutput(data2, false);
		},
		this);
	obs_data_array_release(outputs2);
}

void MultistreamDock::LoadOutput(obs_data_t *output_data, bool vertical)
{
	auto nameChars = obs_data_get_string(output_data, "name");
	auto name = QString::fromUtf8(nameChars);
	if (vertical) {
		for (int i = 0; i < verticalCanvasOutputLayout->count(); i++) {
			auto item = verticalCanvasOutputLayout->itemAt(i);
			auto oName = item->widget()->objectName();
			if (oName == name) {
				return;
			}
		}
	} else {
		for (int i = 1; i < mainCanvasOutputLayout->count(); i++) {
			auto item = mainCanvasOutputLayout->itemAt(i);
			auto oName = item->widget()->objectName();
			if (oName == name) {
				return;
			}
		}
	}
	auto streamButton = new QPushButton;
	for (auto it = outputs.begin(); it != outputs.end(); it++) {
		if (std::get<std::string>(*it) != nameChars) {
			continue;
		}
		auto video_encoder = obs_output_get_video_encoder(std::get<obs_output_t *>(*it));
		const bool shared = std::count_if(outputs.begin(), outputs.end(), [video_encoder](const auto &o) {
					    return obs_output_get_video_encoder(std::get<obs_output_t *>(o)) == video_encoder;
				    }) > 1;
		if (obs_data_get_bool(output_data, "advanced") && video_encoder && !shared &&
		    strcmp(obs_encoder_get_id(video_encoder), obs_data_get_string(output_data, "video_encoder")) == 0) {
			OBSDataAutoRelease ves = obs_data_get_obj(output_data, "video_encoder_settings");
			obs_encoder_update(video_encoder, ves);
			// changed while running, no longer what its key says: not offered to other outputs
			std::get<EncoderKeys>(*it).first.clear();
		}
		std::get<QPointer<QPushButton>>(*it) = streamButton;
	}
	auto streamGroup = new QGroupBox;
	streamGroup->setStyleSheet(outputGroupStyle);
	streamGroup->setObjectName(name);
	auto streamLayout = new QVBoxLayout;

	auto l2 = new QHBoxLayout;

	const bool record = ConfigUtils::isRecord(output_data);
	auto platformIconLabel = new QLabel;
	auto platformIcon = ConfigUtils::getPlatformIcon(ConfigUtils::getPlatform(output_data));

	platformIconLabel->setPixmap(platformIcon.pixmap(outputPlatformIconSize, outputPlatformIconSize));

	l2->addWidget(platformIconLabel);

	l2->addWidget(new QLabel(name), 1);

	streamButton->setMinimumHeight(30);
	streamButton->setObjectName(QStringLiteral("canvasStream"));
	streamButton->setIcon(streamInactiveIcon);
	streamButton->setCheckable(true);
	streamButton->setChecked(false);
	outputButtonStyle(streamButton);

	connect(streamButton, &QPushButton::clicked, [this, streamButton, vertical, record, data = OBSData(output_data)] {
		const bool start = streamButton->isChecked();
		const char *output_name = obs_data_get_string(data, "name");
		bool ok = record || ConfirmStream(start);
		if (!ok) {
		} else if (vertical) {
			struct calldata cd;
			calldata_init(&cd);
			calldata_set_string(&cd, "name", output_name);
			ok = proc_handler_call(obs_get_proc_handler(),
					       start ? "vertical_start_stream_output" : "vertical_stop_stream_output", &cd) ||
			     !start;
			calldata_free(&cd);
		} else {
			blog(LOG_INFO, "[Multistream] %s %s clicked '%s'", start ? "start" : "stop", record ? "record" : "stream",
			     output_name);
			ok = !start || StartOutput(data, streamButton);
			for (auto &o : outputs) {
				if (start || std::get<std::string>(o) != output_name) {
					continue;
				}
				obs_queue_task(
					OBS_TASK_GRAPHICS,
					[](void *param) {
						obs_output_stop((obs_output_t *)param);
						obs_output_release((obs_output_t *)param);
					},
					obs_output_get_ref(std::get<obs_output_t *>(o)), false);
			}
		}
		if (!ok) {
			streamButton->setChecked(!start);
		}
		outputButtonStyle(streamButton);
	});
	//streamButton->setSizePolicy(sp2);
	streamButton->setToolTip(QString::fromUtf8(obs_module_text(record ? "Record" : "Stream")));
	l2->addWidget(streamButton);
	streamLayout->addLayout(l2);

	streamGroup->setLayout(streamLayout);

	if (vertical) {
		verticalCanvasOutputLayout->addWidget(streamGroup);
	} else {
		mainCanvasOutputLayout->addWidget(streamGroup);
	}
}

static void ensure_directory(char *path)
{
#ifdef _WIN32
	char *backslash = strrchr(path, '\\');
	if (backslash) {
		*backslash = '/';
	}
#endif

	char *slash = strrchr(path, '/');
	if (slash) {
		*slash = 0;
		os_mkdirs(path);
		*slash = '/';
	}

#ifdef _WIN32
	if (backslash) {
		*backslash = '\\';
	}
#endif
}

void MultistreamDock::SaveSettings()
{
	char *path = obs_module_config_path("config.json");
	if (!path) {
		return;
	}
	obs_data_t *config = LoadConfigFile(path);
	ensure_directory(path);
	if (!config) {
		config = obs_data_create();
		blog(LOG_WARNING, "[Multistream] New configuration file");
	}
	auto profiles = obs_data_get_array(config, "profiles");
	if (!profiles) {
		profiles = obs_data_array_create();
		obs_data_set_array(config, "profiles", profiles);
	}
	obs_data_t *pd = nullptr;
	if (current_config) {
		auto old_name = obs_data_get_string(current_config, "name");
		auto pc = obs_data_array_count(profiles);
		for (size_t i = 0; i < pc; i++) {
			obs_data_t *t = obs_data_array_item(profiles, i);
			if (!t) {
				continue;
			}
			auto name = obs_data_get_string(t, "name");
			if (strcmp(old_name, name) == 0) {
				pd = t;
				break;
			}
			obs_data_release(t);
		}
	}
	if (!pd) {
		pd = obs_data_create();
		obs_data_array_push_back(profiles, pd);
	}
	obs_data_array_release(profiles);
	char *profile = obs_frontend_get_current_profile();
	obs_data_set_string(pd, "name", profile);
	bfree(profile);
	if (current_config) {
		obs_data_apply(pd, current_config);
	}
	obs_data_release(pd);

	if (obs_data_save_json_safe(config, path, "tmp", "bak")) {
		blog(LOG_INFO, "[Multistream] Saved settings");
	} else {
		blog(LOG_ERROR, "[Multistream] Failed saving settings");
	}
	obs_data_release(config);
	bfree(path);
}

// Identifies the encoder an output asks for, so that outputs set up alike can share one
static std::string EncoderKey(obs_data_t *settings, bool video)
{
	OBSDataAutoRelease es = obs_data_get_obj(settings, video ? "video_encoder_settings" : "audio_encoder_settings");
	QByteArray key = obs_data_get_string(settings, video ? "video_encoder" : "audio_encoder");
	key += ' ' + QJsonDocument::fromJson(obs_data_get_json(es)).toJson(QJsonDocument::Compact); // keys sorted
	if (!video) {
		return (key + ' ' + QByteArray::number(obs_data_get_int(settings, "audio_track"))).toStdString();
	}
	const bool scale = obs_data_get_bool(settings, "scale");
	key += ' ' + QByteArray::number(std::max<long long>(obs_data_get_int(settings, "frame_rate_divisor"), 1));
	for (auto name : {"width", "height", "scale_type"}) {
		key += ' ' + QByteArray::number(scale ? obs_data_get_int(settings, name) : 0);
	}
	return key.toStdString();
}

bool MultistreamDock::StartOutput(obs_data_t *settings, QPushButton *streamButton)
{
	if (!settings) {
		return false;
	}

	const char *name = obs_data_get_string(settings, "name");
	for (auto it = outputs.begin(); it != outputs.end(); it++) {
		if (std::get<std::string>(*it) == name) {
			DestroyOutput(std::get<obs_output_t *>(*it));
			outputs.erase(it);
			break;
		}
	}
	const bool record = ConfigUtils::isRecord(settings);
	const bool advanced = obs_data_get_bool(settings, "advanced");
	const char *venc_name = advanced ? obs_data_get_string(settings, "video_encoder") : "";
	const char *aenc_name = advanced ? obs_data_get_string(settings, "audio_encoder") : "";
	obs_encoder_t *venc = nullptr;
	obs_encoder_t *aenc = nullptr;
	if (!venc_name[0] || !aenc_name[0]) {
		// share the encoders of the main stream, a recording those of the main recording when not streaming
		const char *error = nullptr;
		OBSOutputAutoRelease main_output = obs_frontend_get_streaming_output();
		if (record && !obs_output_active(main_output)) {
			main_output = obs_frontend_get_recording_output();
		}
		if (!obs_output_active(main_output)) {
			error = "MainOutputNotActive";
		} else {
			if (!venc_name[0]) {
				venc = obs_output_get_video_encoder2(
					main_output, advanced ? obs_data_get_int(settings, "video_encoder_index") : 0);
			}
			if (!aenc_name[0]) {
				aenc = obs_output_get_audio_encoder(
					main_output, advanced ? obs_data_get_int(settings, "audio_encoder_index") : 0);
			}
			if ((!venc_name[0] && !venc) || (!aenc_name[0] && !aenc)) {
				error = "MainOutputEncoderIndexNotFound";
			}
		}
		if (error) {
			blog(LOG_WARNING, "[Multistream] failed to start stream '%s': %s", name, error);
			QMessageBox::warning(this, QString::fromUtf8(obs_module_text(error)),
					     QString::fromUtf8(obs_module_text(error)));
			return false;
		}
	}
	// encoders created here are owned by the output, which takes its own reference
	OBSEncoderAutoRelease own_venc;
	OBSEncoderAutoRelease own_aenc;
	// outputs asking for the same encoder with the same settings share the one that is already running
	EncoderKeys keys;
	if (venc_name[0]) {
		keys.first = EncoderKey(settings, true);
	}
	if (aenc_name[0]) {
		keys.second = EncoderKey(settings, false);
	}
	for (auto &o : outputs) {
		if (venc_name[0] && std::get<EncoderKeys>(o).first == keys.first) {
			venc = obs_output_get_video_encoder(std::get<obs_output_t *>(o));
		}
		if (aenc_name[0] && std::get<EncoderKeys>(o).second == keys.second) {
			aenc = obs_output_get_audio_encoder(std::get<obs_output_t *>(o), 0);
		}
	}
	if (venc_name[0] && !venc) {
		OBSDataAutoRelease s = obs_data_create();
		OBSDataAutoRelease ves = obs_data_get_obj(settings, "video_encoder_settings");
		obs_data_apply(s, ves);
		own_venc =
			obs_video_encoder_create(venc_name, (std::string("multistream_video_encoder_") + name).c_str(), s, nullptr);
		venc = own_venc;
		obs_encoder_set_video(venc, obs_get_video());
		auto divisor = obs_data_get_int(settings, "frame_rate_divisor");
		if (divisor > 1) {
			obs_encoder_set_frame_rate_divisor(venc, (uint32_t)divisor);
		}
		if (obs_data_get_bool(settings, "scale")) {
			obs_encoder_set_scaled_size(venc, (uint32_t)obs_data_get_int(settings, "width"),
						    (uint32_t)obs_data_get_int(settings, "height"));
			obs_encoder_set_gpu_scale_type(venc, (obs_scale_type)obs_data_get_int(settings, "scale_type"));
		}
	}
	if (aenc_name[0] && !aenc) {
		OBSDataAutoRelease s = obs_data_create();
		OBSDataAutoRelease aes = obs_data_get_obj(settings, "audio_encoder_settings");
		obs_data_apply(s, aes);
		own_aenc = obs_audio_encoder_create(aenc_name, (std::string("multistream_audio_encoder_") + name).c_str(), s,
						    obs_data_get_int(settings, "audio_track"), nullptr);
		aenc = own_aenc;
		obs_encoder_set_audio(aenc, obs_get_audio());
	}
	if (!aenc || !venc) {
		return false;
	}
	config_t *config = obs_frontend_get_profile_config();
	const std::string output_name = std::string("multistream_output_") + name;
	obs_output_t *output;
	if (record) {
		// a file named as OBS names its recordings plus the name of the output, in its own folder or that of OBS
		BPtr<char> obs_dir = obs_frontend_get_current_record_output_path();
		const char *dir = obs_data_get_string(settings, "path");
		const char *format = obs_data_get_string(settings, "format");
		const char *filename = config ? config_get_string(config, "Output", "FilenameFormatting") : nullptr;
		const auto suffix = QString::fromUtf8(name).replace(QRegularExpression("[<>:\"/\\\\|?*%]"), "_");
		BPtr<char> file = os_generate_formatted_filename(
			format[0] ? format : "mkv", true,
			((filename && filename[0] ? filename : "%CCYY-%MM-%DD %hh-%mm-%ss") + (" " + suffix.toStdString())).c_str());
		os_mkdirs(dir[0] ? dir : obs_dir.Get());
		OBSDataAutoRelease s = obs_data_create();
		obs_data_set_string(s, "path", (std::string(dir[0] ? dir : obs_dir.Get()) + "/" + file.Get()).c_str());
		output = obs_output_create("ffmpeg_muxer", output_name.c_str(), s, nullptr);
	} else {
		auto server = obs_data_get_string(settings, "stream_server");
		if (!server || !strlen(server)) {
			server = obs_data_get_string(settings, "server");
			if (server && strlen(server)) {
				obs_data_set_string(settings, "stream_server", server);
			}
		}
		bool whip = strstr(server, "whip") != nullptr;
		auto s = obs_data_create();
		obs_data_set_string(s, "server", server);
		auto key = obs_data_get_string(settings, "stream_key");
		if (!key || !strlen(key)) {
			key = obs_data_get_string(settings, "key");
			if (key && strlen(key)) {
				obs_data_set_string(settings, "stream_key", key);
			}
		}
		if (whip) {
			obs_data_set_string(s, "bearer_token", key);
		} else {
			obs_data_set_string(s, "key", key);
		}
		//use_auth
		//username
		//password
		std::string service_name = "multistream_service_";
		service_name += name;
		auto service = obs_service_create(whip ? "whip_custom" : "rtmp_custom", service_name.c_str(), s, nullptr);
		obs_data_release(s);

		const char *type = obs_service_get_preferred_output_type(service);
		if (!type) {
			type = "rtmp_output";
			if (strncmp(server, "ftl", 3) == 0) {
				type = "ftl_output";
			} else if (strncmp(server, "rtmp", 4) != 0) {
				type = "ffmpeg_mpegts_muxer";
			}
		}
		output = obs_output_create(type, output_name.c_str(), nullptr, nullptr);
		obs_output_set_service(output, service);
	}

	if (config && !record) {
		obs_data_t *output_settings = obs_data_create();
		obs_data_set_string(output_settings, "bind_ip", config_get_string(config, "Output", "BindIP"));
		obs_data_set_string(output_settings, "ip_family", config_get_string(config, "Output", "IPFamily"));
		obs_output_update(output, output_settings);
		obs_data_release(output_settings);

		bool useDelay = config_get_bool(config, "Output", "DelayEnable");
		auto delaySec = (uint32_t)config_get_int(config, "Output", "DelaySec");
		bool preserveDelay = config_get_bool(config, "Output", "DelayPreserve");
		obs_output_set_delay(output, useDelay ? delaySec : 0, preserveDelay ? OBS_OUTPUT_DELAY_PRESERVE : 0);
	}

	signal_handler_t *signal = obs_output_get_signal_handler(output);
	signal_handler_connect(signal, "start", stream_output_start, this);
	signal_handler_connect(signal, "stop", stream_output_stop, this);

	obs_output_set_video_encoder(output, venc);
	obs_output_set_audio_encoder(output, aenc, 0);

	if (!obs_output_start(output)) {
		const char *error = obs_output_get_last_error(output);
		if (!error || !error[0]) {
			error = obs_frontend_get_locale_string("Output.StartStreamFailed");
		}
		blog(LOG_WARNING, "[Multistream] failed to start stream '%s': %s", name, error);
		QMessageBox::warning(this, QString::fromUtf8(name), QString::fromUtf8(error));
		DestroyOutput(output);
		return false;
	}

	outputs.push_back({name, output, streamButton, keys});

	return true;
}

// Output signals arrive on output threads, the outputs and their buttons belong to the UI thread
void MultistreamDock::OutputSignal(void *data, calldata_t *calldata, bool started)
{
	auto md = (MultistreamDock *)data;
	auto output = (obs_output_t *)calldata_ptr(calldata, "output");
	QMetaObject::invokeMethod(
		md, [md, output, started, ref = OBSOutput(output)] { md->OutputStateChanged(output, started); },
		Qt::QueuedConnection);
}

void MultistreamDock::stream_output_start(void *data, calldata_t *calldata)
{
	OutputSignal(data, calldata, true);
}

void MultistreamDock::stream_output_stop(void *data, calldata_t *calldata)
{
	OutputSignal(data, calldata, false);
}

void MultistreamDock::OutputStateChanged(obs_output_t *output, bool started)
{
	for (auto it = outputs.begin(); it != outputs.end(); it++) {
		if (std::get<obs_output_t *>(*it) != output) {
			continue;
		}
		if (vendor) {
			OBSDataAutoRelease d = obs_data_create();
			obs_data_set_string(d, "name", std::get<std::string>(*it).c_str());
			obs_websocket_vendor_emit_event(vendor, started ? "output_started" : "output_stopped", d);
		}
		setButtonChecked(std::get<QPointer<QPushButton>>(*it), started);
		if (!started) {
			DestroyOutput(output);
			outputs.erase(it);
		}
		return;
	}
}

void MultistreamDock::LoadVerticalOutputs()
{
	auto ph = obs_get_proc_handler();
	struct calldata cd;
	calldata_init(&cd);
	const bool hasVertical = proc_handler_call(ph, "vertical_get_stream_settings", &cd);
	verticalCanvasLayout->parentWidget()->setVisible(hasVertical); // only shown when Vertical is installed
	if (!hasVertical) {
		calldata_free(&cd);
		return;
	}

	if (vertical_outputs) {
		obs_data_array_release(vertical_outputs);
	}
	vertical_outputs = (obs_data_array_t *)calldata_ptr(&cd, "outputs");

	calldata_free(&cd);
	int idx = 0;
	while (auto item = verticalCanvasOutputLayout->itemAt(idx)) {
		auto streamGroup = item->widget();
		verticalCanvasOutputLayout->removeWidget(streamGroup);
		RemoveWidget(streamGroup);
	}

	obs_data_array_enum(
		vertical_outputs,
		[](obs_data_t *data2, void *param) {
			auto d = (MultistreamDock *)param;
			d->LoadOutput(data2, true);
		},
		this);
}

void MultistreamDock::storeMainStreamEncoders()
{
	if (!current_config) {
		return;
	}
	struct obs_video_info ovi = {0};
	obs_get_video_info(&ovi);
	double fps = ovi.fps_den > 0 ? (double)ovi.fps_num / (double)ovi.fps_den : 0.0;
	auto output = obs_frontend_get_streaming_output();
	bool found = false;
	for (auto i = 0; i < MAX_OUTPUT_VIDEO_ENCODERS; i++) {
		auto encoder = obs_output_get_video_encoder2(output, i);
		QString settingName = QString::fromUtf8("video_encoder_description") + QString::number(i);
		if (encoder) {
			found = true;
			auto mainEncoderDescription = QString::number(obs_encoder_get_width(encoder)) + "x" +
						      QString::number(obs_encoder_get_height(encoder));
			auto divisor = obs_encoder_get_frame_rate_divisor(encoder);
			if (divisor > 0) {
				mainEncoderDescription +=
					QString::fromUtf8(" ") + QString::number(fps / divisor, 'g', 4) + QString::fromUtf8("fps");
			}

			auto settings = obs_encoder_get_settings(encoder);
			auto bitrate = settings ? obs_data_get_int(settings, "bitrate") : 0;
			if (bitrate > 0) {
				mainEncoderDescription +=
					QString::fromUtf8(" ") + QString::number(bitrate) + QString::fromUtf8("Kbps");
			}
			obs_data_release(settings);

			obs_data_set_string(current_config, settingName.toUtf8().constData(),
					    mainEncoderDescription.toUtf8().constData());

		} else if (found && obs_data_has_user_value(current_config, settingName.toUtf8().constData())) {
			obs_data_unset_user_value(current_config, settingName.toUtf8().constData());
		}
	}
	obs_output_release(output);
}

void MultistreamDock::LoadWebsocket()
{
	if (vendor) {
		return;
	}
	vendor = obs_websocket_register_vendor("multistream");
	if (!vendor) {
		blog(LOG_ERROR, "[Multistream] Failed to register websocket vendor");
		return;
	}
	obs_websocket_vendor_register_request(vendor, "version", vendor_request_version, this);
	obs_websocket_vendor_register_request(vendor, "get_outputs", vendor_request_get_outputs, this);
	obs_websocket_vendor_register_request(vendor, "start_output", vendor_request_start_output, this);
	obs_websocket_vendor_register_request(vendor, "stop_output", vendor_request_stop_output, this);
}

void MultistreamDock::vendor_request_version(obs_data_t *request_data, obs_data_t *response_data, void *self)
{
	UNUSED_PARAMETER(request_data);
	UNUSED_PARAMETER(self);
	obs_data_set_string(response_data, "version", PROJECT_VERSION);
	obs_data_set_bool(response_data, "success", true);
}

void MultistreamDock::vendor_request_get_outputs(obs_data_t *request_data, obs_data_t *response_data, void *self)
{
	UNUSED_PARAMETER(request_data);
	auto md = (MultistreamDock *)self;
	auto outputs3 = obs_data_array_create();
	auto outputs2 = obs_data_get_array(md->current_config, "outputs");
	obs_data_array_enum(
		outputs2,
		[](obs_data_t *o, void *data) {
			auto outputs3 = (obs_data_array_t *)data;
			auto o2 = obs_data_create();
			obs_data_set_string(o2, "name", obs_data_get_string(o, "name"));
			obs_data_set_bool(o2, "vertical", false);
			obs_data_array_push_back(outputs3, o2);
			obs_data_release(o2);
		},
		outputs3);
	obs_data_array_release(outputs2);
	if (md->vertical_outputs) {
		obs_data_array_enum(
			md->vertical_outputs,
			[](obs_data_t *o, void *data) {
				auto outputs3 = (obs_data_array_t *)data;
				auto o2 = obs_data_create();
				obs_data_set_string(o2, "name", obs_data_get_string(o, "name"));
				obs_data_set_bool(o2, "vertical", true);
				obs_data_array_push_back(outputs3, o2);
				obs_data_release(o2);
			},
			outputs3);
	}
	obs_data_set_array(response_data, "outputs", outputs3);
	obs_data_array_release(outputs3);
	obs_data_set_bool(response_data, "success", true);
}

static void vendor_request_set_output(obs_data_t *request_data, obs_data_t *response_data, MultistreamDock *md, bool start)
{
	auto name = QString::fromUtf8(obs_data_get_string(request_data, "name"));
	if (name.isEmpty()) {
		obs_data_set_bool(response_data, "success", false);
		obs_data_set_string(response_data, "error", "Missing name");
		return;
	}
	bool success = false;
	QMetaObject::invokeMethod(
		md,
		[md, &success, &name, start] {
			auto w = md->findChild<QGroupBox *>(name);
			if (!w) {
				return;
			}
			auto button = w->findChild<QPushButton *>(QStringLiteral("canvasStream"));
			if (button && button->isChecked() != start) {
				QMetaObject::invokeMethod(button, [button] { button->click(); }, Qt::QueuedConnection);
			}
			success = true;
		},
		Qt::BlockingQueuedConnection);
	obs_data_set_bool(response_data, "success", success);
	if (!success) {
		obs_data_set_string(response_data, "error", "Output not found");
	}
}

void MultistreamDock::vendor_request_start_output(obs_data_t *request_data, obs_data_t *response_data, void *self)
{
	vendor_request_set_output(request_data, response_data, (MultistreamDock *)self, true);
}

void MultistreamDock::vendor_request_stop_output(obs_data_t *request_data, obs_data_t *response_data, void *self)
{
	vendor_request_set_output(request_data, response_data, (MultistreamDock *)self, false);
}
