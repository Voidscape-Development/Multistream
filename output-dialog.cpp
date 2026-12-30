#include "output-dialog.hpp"

#include "config-utils.hpp"
#include "obs-module.h"
#include "stream-key-input.hpp"
#include "util/platform.h"
#include <obs-frontend-api.h>
#include <obs.hpp>
#include <QAbstractButton>
#include <QComboBox>
#include <QDialog>
#include <QFileDialog>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QToolButton>
#include <QVBoxLayout>

// Reset output values, e.g. when user hits the back button
void OutputDialog::resetOutputs()
{
	outputName = QString("");
	outputServer = QString("");
	outputKey = QString("");
}

// For validating the current values and then updating the confirm button state
void OutputDialog::validateOutputs(QPushButton *confirmButton)
{

	if (outputName.isEmpty() || otherNames.contains(outputName)) {
		confirmButton->setEnabled(false);
	} else if (record) { // without a folder it follows the recording path of OBS
		confirmButton->setEnabled(true);
	} else if (outputServer.isEmpty()) {
		confirmButton->setEnabled(false);
	} else if (outputKey.isEmpty() && !outputServer.contains("whip", Qt::CaseInsensitive) &&
		   !outputServer.startsWith("srt://", Qt::CaseInsensitive) &&
		   !outputServer.startsWith("rist://", Qt::CaseInsensitive)) {
		confirmButton->setEnabled(false);
	} else {
		confirmButton->setEnabled(true);
	}
}

// Helper for generating info QLabels
QLabel *generateInfoLabel(std::string text)
{
	auto label = new QLabel;
	label->setTextFormat(Qt::RichText);
	label->setOpenExternalLinks(true);
	label->setText(QString::fromUtf8(obs_module_text(text.c_str())));
	label->setWordWrap(true);
	label->setAlignment(Qt::AlignTop);

	return label;
}

// Helper for generating form QLabels
QLabel *generateFormLabel(std::string text)
{
	auto label = new QLabel(QString::fromUtf8(obs_module_text(text.c_str())));
	label->setStyleSheet("font-weight: bold;");

	return label;
}

// Helper for generating output name field
QLineEdit *OutputDialog::generateOutputNameField(std::string text, QPushButton *confirmButton, bool edit)
{
	auto field = new QLineEdit;
	field->setText(QString::fromUtf8(obs_module_text(text.c_str())));
	field->setStyleSheet("padding: 4px 8px;");

	if (edit) { // edit mode, set field value from output value
		field->setText(outputName);
	}

	connect(field, &QLineEdit::textEdited, [this, field, confirmButton] {
		outputName = field->text();
		validateOutputs(confirmButton);
	});

	return field;
}

// Helper for generating output server field
QLineEdit *OutputDialog::generateOutputServerField(QPushButton *confirmButton, bool locked, bool edit)
{
	auto field = new QLineEdit;
	field->setStyleSheet("padding: 4px 8px;");
	field->setDisabled(locked);

	if (edit) { // edit mode, set field value from output value
		field->setText(outputServer);
	}

	if (!locked) {
		connect(field, &QLineEdit::textEdited, [this, field, confirmButton] {
			outputServer = field->text();
			validateOutputs(confirmButton);
		});
	}

	return field;
}

// Helper for generating QComboBoxes for server selection
QComboBox *OutputDialog::generateOutputServerCombo(std::string service, QPushButton *confirmButton, bool edit)
{
	auto combo = new QComboBox;
	combo->setMinimumHeight(30);
	combo->setStyleSheet("padding: 4px 8px;");

	if (service == "Twitch") {
		auto twitch_cache = obs_module_get_config_path(obs_get_module("rtmp-services"), "twitch_ingests.json");
		if (twitch_cache) {
			auto json = obs_data_create_from_json_file(twitch_cache);
			bfree(twitch_cache);
			combo->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Default")),
				       QString::fromUtf8("rtmp://live.twitch.tv/app"));
			auto ingests = obs_data_get_array(json, "ingests");
			obs_data_array_enum(
				ingests,
				[](obs_data_t *ingest_data, void *param) {
					auto c = (QComboBox *)param;
					auto url = QString::fromUtf8(obs_data_get_string(ingest_data, "url_template"));
					url.replace(QString::fromUtf8("/{stream_key}"), QString::fromUtf8(""));
					c->addItem(QString::fromUtf8(obs_data_get_string(ingest_data, "name")), url);
				},
				combo);
			obs_data_array_release(ingests);
			obs_data_release(json);
		}
	} else if (service == "Twitter") {
		combo->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Default")),
			       QString::fromUtf8("rtmps://a.live.x.com/x"));
	}

	// turn the servers rtmp-services lists for this service into selectable options
	auto module = obs_get_module("rtmp-services");
	auto servicesPath = module ? obs_module_get_config_path(module, "services.json") : nullptr;
	auto absolutePath = servicesPath ? os_get_abs_path_ptr(servicesPath) : nullptr;
	OBSDataAutoRelease allData = absolutePath ? obs_data_create_from_json_file(absolutePath) : nullptr;
	OBSDataArrayAutoRelease servicesData = obs_data_get_array(allData, "services");
	bfree(servicesPath);
	bfree(absolutePath);
	const size_t total = obs_data_array_count(servicesData);
	for (size_t idx = 0; idx < total; idx++) {
		OBSDataAutoRelease item = obs_data_array_item(servicesData, idx);
		if (service != obs_data_get_string(item, "name")) {
			continue;
		}
		OBSDataArrayAutoRelease servers = obs_data_get_array(item, "servers");
		obs_data_array_enum(
			servers,
			[](obs_data_t *server, void *param) {
				((QComboBox *)param)
					->addItem(QString::fromUtf8(obs_data_get_string(server, "name")),
						  QString::fromUtf8(obs_data_get_string(server, "url")));
			},
			combo);
		break;
	}

	// If we're edit, look up the current value for outputServer and try to set the index
	if (edit) {
		auto selectionIndex = combo->findData(outputServer);
		if (selectionIndex != -1) {
			combo->setCurrentIndex(selectionIndex);
		}
	}

	// Hook event up after
	connect(combo, &QComboBox::currentIndexChanged, [this, combo, confirmButton] {
		outputServer = combo->currentData().toString();
		validateOutputs(confirmButton);
	});

	return combo;
}

// Helper for generating output key field
QLineEdit *OutputDialog::generateOutputKeyField(QPushButton *confirmButton, bool edit)
{
	auto field = new StreamKeyInput;
	field->setStyleSheet("padding: 4px 8px;");

	if (edit) { // edit mode, set field value from output value
		field->setText(outputKey);
	}

	// Immediately hide
	field->setEchoMode(StreamKeyInput::EchoMode::Password);

	// On focus, show field
	connect(field, &StreamKeyInput::focusGained, [this, field] { field->setEchoMode(StreamKeyInput::EchoMode::Normal); });

	// On blur, hide field
	connect(field, &StreamKeyInput::focusLost, [this, field] { field->setEchoMode(StreamKeyInput::EchoMode::Password); });

	connect(field, &QLineEdit::textEdited, [this, field, confirmButton] {
		outputKey = field->text();
		validateOutputs(confirmButton);
	});

	return field;
}

// Helper for generating wizard button layout
QHBoxLayout *OutputDialog::generateWizardButtonLayout(QPushButton *confirmButton, QPushButton *serviceButton, bool edit)
{
	auto layout = new QHBoxLayout;
	layout->setSpacing(0);
	layout->setContentsMargins(0, 0, 0, 0);

	if (!edit && serviceButton != nullptr) { // Not edit mode and we have a service (back) button
		layout->addWidget(serviceButton, 1);
		layout->addStretch(1);

		layout->addWidget(confirmButton, 0, Qt::AlignRight);
	} else { // edit mode, push the button to the right
		layout->addWidget(confirmButton, 0, Qt::AlignRight);
	}

	return layout;
}

// Helper for generating QPushButtons w/ style
QPushButton *generateButton(QString text)
{
	auto button = new QPushButton;
	button->setText(text);
	button->setStyleSheet("padding: 4px 12px;");
	button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

	return button;
}

// Helper for generating back button
QPushButton *OutputDialog::generateBackButton()
{
	auto button = generateButton(QString::fromUtf8(obs_module_text("BackButton")));

	connect(button, &QPushButton::clicked, [this] {
		auto page = stackedWidget->widget(1);
		stackedWidget->removeWidget(page); // back to the service selection
		page->deleteLater();
		resetOutputs();
	});

	return button;
}

QToolButton *OutputDialog::selectionButton(std::string title, int platform)
{
	auto button = new QToolButton;

	button->setText(QString::fromUtf8(title));
	button->setIcon(ConfigUtils::getPlatformIcon((ConfigUtils::Platform)platform));
	button->setIconSize(QSize(32, 32));
	button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
	button->setStyleSheet(
		"min-width: 110px; max-width: 110px; min-height: 90px; max-height: 90px; padding-top: 16px; font-weight: bold;");

	connect(button, &QPushButton::clicked,
		[this, platform] { stackedWidget->setCurrentIndex(stackedWidget->addWidget(WizardInfoPage(platform))); });

	return button;
}

void OutputDialog::apply(obs_data_t *output)
{
	obs_data_set_string(output, "name", outputName.toUtf8().constData());
	if (record) {
		obs_data_set_string(output, "type", "record");
	}
	obs_data_set_string(output, record ? "path" : "stream_server", outputServer.toUtf8().constData());
	obs_data_set_string(output, record ? "format" : "stream_key", outputKey.toUtf8().constData());
}

OutputDialog::OutputDialog(QDialog *parent, QStringList _otherNames, bool _allowRecord, obs_data_t *output)
	: QDialog(parent),
	  otherNames(_otherNames),
	  allowRecord(_allowRecord),
	  record(ConfigUtils::isRecord(output)),
	  outputName(QString::fromUtf8(obs_data_get_string(output, "name"))),
	  outputServer(QString::fromUtf8(obs_data_get_string(output, record ? "path" : "stream_server"))),
	  outputKey(QString::fromUtf8(obs_data_get_string(output, record ? "format" : "stream_key")))
{
	const bool edit = output != nullptr;
	setModal(true);
	setContentsMargins(0, 0, 0, 0);
	setFixedSize(650, 400);

	auto layout = new QVBoxLayout;
	if (edit) {
		// Show the page of the platform the output belongs to
		layout->addWidget(WizardInfoPage(ConfigUtils::getPlatform(output), true));
	} else {
		stackedWidget = new QStackedWidget;
		stackedWidget->setStyleSheet("padding: 0px; margin: 0px;");
		stackedWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

		// Service selection page, the page of the chosen platform is added when it is picked
		stackedWidget->addWidget(WizardServicePage());

		layout->setContentsMargins(0, 0, 0, 0);
		layout->addWidget(stackedWidget, 1);
	}
	setLayout(layout);
	setWindowTitle(obs_module_text(edit ? "EditOutputWindowTitle" : "NewOutputWindowTitle"));
	show();
}

QWidget *OutputDialog::WizardServicePage()
{
	auto page = new QWidget(this);
	auto pageLayout = new QVBoxLayout;
	pageLayout->setAlignment(Qt::AlignTop);

	auto description = new QLabel(QString::fromUtf8(obs_module_text("NewOutputSelectService")));
	description->setWordWrap(true);
	description->setStyleSheet("margin-bottom: 20px;");
	pageLayout->addWidget(description);

	// service selection, five to a row
	auto selectionLayout = new QGridLayout;
	selectionLayout->setAlignment(Qt::AlignCenter);

	pageLayout->addSpacerItem(new QSpacerItem(20, 45, QSizePolicy::Fixed, QSizePolicy::Fixed));

	std::vector<std::pair<std::string, int>> services = {
		{"Twitch", ConfigUtils::Twitch},       {"YouTube", ConfigUtils::YouTube},
		{"TikTok", ConfigUtils::TikTok},       {"Facebook", ConfigUtils::Facebook},
		{"X (Twitter)", ConfigUtils::Twitter}, {"Kick", ConfigUtils::Kick},
		{"Vimeo", ConfigUtils::Vimeo},         {obs_module_text("OtherService"), ConfigUtils::Unknown},
	};
	if (allowRecord) {
		services.push_back({obs_module_text("Recording"), ConfigUtils::Record});
	}
	for (int i = 0; i < (int)services.size(); i++) {
		selectionLayout->addWidget(selectionButton(services[i].first, services[i].second), i / 5, i % 5);
	}

	pageLayout->addLayout(selectionLayout);
	page->setLayout(pageLayout);

	return page;
}

// What differs between the platform pages, indexed by ConfigUtils::Platform
static const struct {
	const char *name;    // prefix of the page's locale keys
	const char *service; // rtmp-services entry to list servers from, if any
	const char *server;  // preset server url, if any
} platformPages[] = {
	{},
	{"Kick", nullptr, "rtmps://fa723fc1b171.global-contribute.live-video.net"},
	{"YouTube", "YouTube - RTMPS", nullptr},
	{"Twitter", "Twitter", nullptr},
	{"Custom", nullptr, nullptr},
	{"Twitch", "Twitch", nullptr},
	{"Vimeo", "Vimeo", nullptr},
	{"TikTok", nullptr, nullptr},
	{"Facebook", nullptr, "rtmps://rtmp-api.facebook.com:443/rtmp/"},
	{"Record", nullptr, nullptr},
};

QWidget *OutputDialog::WizardInfoPage(int platform, bool edit)
{
	const auto &info = platformPages[platform];
	const std::string name = info.name;
	const bool locked = platform == ConfigUtils::Kick; // the server url of Kick is fixed
	record = platform == ConfigUtils::Record;

	auto page = new QWidget(this);
	page->setStyleSheet("padding: 0px; margin: 0px;");

	// Layout
	auto pageLayout = new QVBoxLayout;
	pageLayout->setSpacing(12);

	// Heading
	pageLayout->addWidget(generateInfoLabel(name + (edit ? "ServiceInfoEdit" : "ServiceInfo")));

	// Confirm button - initialised here so we can set state in form input connects
	auto confirmButton = generateButton(QString::fromUtf8(obs_module_text(edit ? "SaveOutput" : "CreateOutput")));
	connect(confirmButton, &QPushButton::clicked, this, &QDialog::accept);

	// Form
	auto formLayout = new QFormLayout;
	formLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
	formLayout->setLabelAlignment(Qt::AlignRight | Qt::AlignTrailing | Qt::AlignVCenter);
	formLayout->setSpacing(12);

	// Output name
	auto outputNameField = generateOutputNameField(name + "Output", confirmButton, edit);
	formLayout->addRow(generateFormLabel("OutputName"), outputNameField);

	// Server: a list from rtmp-services, a preset url or free text
	QComboBox *serverCombo = info.service ? generateOutputServerCombo(info.service, confirmButton, edit) : nullptr;
	QLineEdit *serverField = info.service ? nullptr : generateOutputServerField(confirmButton, locked, edit);
	if (serverField && info.server && (locked || !edit)) {
		serverField->setText(info.server);
	}
	if (record) { // a folder to pick, the recording path of OBS while left empty
		char *path = obs_frontend_get_current_record_output_path();
		serverField->setPlaceholderText(QString::fromUtf8(path));
		bfree(path);
		auto browse = generateButton(QString::fromUtf8(obs_frontend_get_locale_string("Browse")));
		connect(browse, &QPushButton::clicked, [this, serverField] {
			const auto dir = QFileDialog::getExistingDirectory(this, QString(), serverField->text());
			if (!dir.isEmpty()) {
				serverField->setText(outputServer = dir);
			}
		});
		auto pathLayout = new QHBoxLayout;
		pathLayout->addWidget(serverField, 1);
		pathLayout->addWidget(browse);
		formLayout->addRow(generateFormLabel(name + "Server"), pathLayout);
	} else {
		formLayout->addRow(generateFormLabel(name + "Server"), serverCombo ? (QWidget *)serverCombo : serverField);
	}
	formLayout->addWidget(generateInfoLabel(name + "ServerInfo"));

	// Stream key, or the format of a recording
	QComboBox *formatCombo = record ? new QComboBox : nullptr;
	QLineEdit *outputKeyField = record ? nullptr : generateOutputKeyField(confirmButton, edit);
	if (formatCombo) {
		formatCombo->addItems({"mkv", "mp4", "mov", "flv", "ts"});
		formatCombo->setCurrentText(outputKey);
		connect(formatCombo, &QComboBox::currentTextChanged, [this](const QString &format) { outputKey = format; });
	}
	formLayout->addRow(generateFormLabel(name + "StreamKey"), formatCombo ? (QWidget *)formatCombo : outputKeyField);
	formLayout->addWidget(generateInfoLabel(name + "StreamKeyInfo"));

	auto contentLayout = new QVBoxLayout;
	contentLayout->addLayout(formLayout);
	contentLayout->addSpacerItem(new QSpacerItem(1, 20, QSizePolicy::Minimum, QSizePolicy::MinimumExpanding));
	pageLayout->addLayout(contentLayout);

	// Controls, with a back button to the service selection when adding
	pageLayout->addLayout(generateWizardButtonLayout(confirmButton, edit ? nullptr : generateBackButton(), edit), 1);
	page->setLayout(pageLayout);

	// Defaults for when we're changed to
	if (!edit) {
		connect(stackedWidget, &QStackedWidget::currentChanged, page,
			[this, page, outputNameField, serverCombo, serverField, outputKeyField, formatCombo, confirmButton] {
				if (stackedWidget->currentWidget() == page) {
					outputName = outputNameField->text();
					outputServer = serverCombo ? serverCombo->currentData().toString() : serverField->text();
					outputKey = formatCombo ? formatCombo->currentText() : outputKeyField->text();
					validateOutputs(confirmButton);
				}
			});
	}

	return page;
}
