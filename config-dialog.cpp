#include "config-dialog.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTextEdit>
#include <QRadioButton>
#include <QPlainTextEdit>
#include <QCompleter>
#include <QDesktopServices>
#include <QUrl>
#include <QIcon>
#include <QTabWidget>
#include <QDialogButtonBox>

#include "obs-module.h"
#include "version.h"
#include <util/dstr.h>

#include <util/platform.h>
#include <util/config-file.h>
#include "output-dialog.hpp"
#include "config-utils.hpp"

void RemoveWidget(QWidget *widget);

OBSBasicSettings::OBSBasicSettings(QMainWindow *parent) : QDialog(parent)
{
	setMinimumWidth(983);
	setMinimumHeight(480);
	setWindowTitle(obs_module_text("MultistreamSettings"));
	setSizeGripEnabled(true);

	listWidget = new QListWidget(this);

	listWidget->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Expanding);
	listWidget->setMaximumWidth(180);
	QListWidgetItem *listwidgetitem = new QListWidgetItem(listWidget);
	listwidgetitem->setIcon(QIcon(QString::fromUtf8(":/settings/images/settings/general.svg")));
	//listwidgetitem->setProperty("themeID", QVariant(QString::fromUtf8("configIconSmall")));
	//listwidgetitem->setProperty("class", "icon-gear");
	//cogsIcon
	listwidgetitem->setText(QString::fromUtf8(obs_module_text("General")));

	listwidgetitem = new QListWidgetItem(listWidget);
	listwidgetitem->setIcon(QIcon(QString::fromUtf8(":/settings/images/settings/stream.svg")));
	listwidgetitem->setText(QString::fromUtf8(obs_module_text("MainCanvas")));

	listwidgetitem = new QListWidgetItem(listWidget);
	listwidgetitem->setIcon(QIcon(QString::fromUtf8(":/settings/images/settings/stream.svg")));
	listwidgetitem->setText(QString::fromUtf8(obs_module_text("VerticalCanvas")));

	listWidget->setCurrentRow(0);
	listWidget->setSpacing(1);

	auto settingsPages = new QStackedWidget;
	settingsPages->setContentsMargins(0, 0, 0, 0);
	settingsPages->setFrameShape(QFrame::NoFrame);
	settingsPages->setLineWidth(0);

	QWidget *generalPage = new QWidget;
	auto generalPageLayout = new QVBoxLayout;
	generalPage->setLayout(generalPageLayout);

	auto infoBox = ConfigUtils::generateSettingsGroupBox(QString::fromUtf8(obs_module_text("WelcomeTitle")));
	infoBox->setStyleSheet("padding-top: 12px");
	auto infoLayout = new QVBoxLayout;
	infoBox->setLayout(infoLayout);

	auto infoLabel = new QLabel(QString::fromUtf8(obs_module_text("WelcomeText")));
	infoLabel->setWordWrap(true);
	infoLayout->addWidget(infoLabel, 1);

	auto buttonGroupBox = new QWidget();
	auto buttonLayout = new QHBoxLayout;
	buttonLayout->setSpacing(8);
	buttonLayout->setAlignment(Qt::AlignCenter);

	generalMainButton = ConfigUtils::generateMenuButton(QString::fromUtf8(obs_module_text("SettingsMainOutputsButton")),
							    QIcon(QString::fromUtf8(":/settings/images/settings/stream.svg")));
	generalVerticalButton = ConfigUtils::generateMenuButton(QString::fromUtf8(obs_module_text("SettingsVerticalOutputsButton")),
								QIcon(QString::fromUtf8(":/settings/images/settings/stream.svg")));

	buttonLayout->addWidget(generalMainButton, 0);
	buttonLayout->addWidget(generalVerticalButton, 0);

	buttonGroupBox->setLayout(buttonLayout);

	generalPageLayout->addWidget(infoBox, 0);
	generalPageLayout->addWidget(buttonGroupBox, 1);

	QScrollArea *scrollArea = new QScrollArea;
	scrollArea->setWidget(generalPage);
	scrollArea->setWidgetResizable(true);
	scrollArea->setLineWidth(0);
	scrollArea->setFrameShape(QFrame::NoFrame);
	settingsPages->addWidget(scrollArea);

	auto mainOutputsPage = new QGroupBox;
	mainOutputsPage->setProperty("customTitle", QVariant(true));
	mainOutputsPage->setStyleSheet(QString("QGroupBox[customTitle=\"true\"]{ padding-top: 4px;}"));
	mainOutputsPage->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);

	scrollArea = new QScrollArea;
	scrollArea->setWidget(mainOutputsPage);
	scrollArea->setWidgetResizable(true);
	scrollArea->setLineWidth(0);
	scrollArea->setFrameShape(QFrame::NoFrame);
	settingsPages->addWidget(scrollArea);

	auto verticalOutputsPage = new QGroupBox;
	verticalOutputsPage->setProperty("customTitle", QVariant(true));
	verticalOutputsPage->setStyleSheet(QString("QGroupBox[customTitle=\"true\"]{ padding-top: 4px;}"));
	verticalOutputsPage->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);

	scrollArea = new QScrollArea;
	scrollArea->setWidget(verticalOutputsPage);
	scrollArea->setWidgetResizable(true);
	scrollArea->setLineWidth(0);
	scrollArea->setFrameShape(QFrame::NoFrame);
	settingsPages->addWidget(scrollArea);

	//mainOutputsPage

	mainOutputsLayout = new QFormLayout;
	mainOutputsLayout->setContentsMargins(9, 2, 9, 9);
	mainOutputsLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
	mainOutputsLayout->setLabelAlignment(Qt::AlignRight | Qt::AlignTrailing | Qt::AlignVCenter);

	auto streaming_title_layout = new QHBoxLayout;
	auto streaming_title = new QLabel(QString::fromUtf8(obs_module_text("MainCanvas")));
	streaming_title->setStyleSheet(QString::fromUtf8("font-weight: bold;"));
	streaming_title_layout->addWidget(streaming_title, 0, Qt::AlignLeft);

	auto addButton = new QPushButton(QIcon(":/res/images/plus.svg"), QString::fromUtf8(obs_module_text("AddOutput")));
	addButton->setProperty("themeID", QVariant(QString::fromUtf8("addIconSmall")));
	addButton->setProperty("class", "icon-plus");

	connect(addButton, &QPushButton::clicked, [this] {
		QStringList otherNames;
		auto main_outputs = obs_data_get_array(main_settings, "outputs");
		obs_data_array_enum(
			main_outputs,
			[](obs_data_t *data2, void *param) {
				((QStringList *)param)->append(QString::fromUtf8(obs_data_get_string(data2, "name")));
			},
			&otherNames);
		obs_data_array_release(main_outputs);
		otherNames.removeDuplicates();
		auto outputDialog = new OutputDialog(this, otherNames);

		outputDialog->setWindowModality(Qt::WindowModal);
		outputDialog->setModal(true);

		if (outputDialog->exec() == QDialog::Accepted) {
			// create a new output
			if (!main_settings)
				return;
			auto outputs = obs_data_get_array(main_settings, "outputs");
			if (!outputs) {
				outputs = obs_data_array_create();
				obs_data_set_array(main_settings, "outputs", outputs);
			}
			auto s = obs_data_create();

			// Set the info from the output dialog
			obs_data_set_string(s, "name", outputDialog->outputName.toUtf8().constData());
			obs_data_set_string(s, "stream_server", outputDialog->outputServer.toUtf8().constData());
			obs_data_set_string(s, "stream_key", outputDialog->outputKey.toUtf8().constData());

			obs_data_array_push_back(outputs, s);
			AddServer(mainOutputsLayout, s, outputs);
			obs_data_array_release(outputs);
			obs_data_release(s);
		}

		delete outputDialog;
	});

	streaming_title_layout->addWidget(addButton, 0, Qt::AlignRight);

	mainOutputsLayout->addRow(streaming_title_layout);

	auto serverGroup = new QGroupBox;
	serverGroup->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
	serverGroup->setStyleSheet(QString("QGroupBox{background-color: %1; padding-top: 4px;}")
					   .arg(palette().color(QPalette::ColorRole::Mid).name(QColor::HexRgb)));

	auto serverLayout = new QFormLayout;
	serverLayout->setContentsMargins(9, 2, 9, 9);
	serverLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
	serverLayout->setLabelAlignment(Qt::AlignRight | Qt::AlignTrailing | Qt::AlignVCenter);

	auto mainTitle = new QLabel(QString::fromUtf8(obs_module_text("SettingsMainCanvasTitle")));
	mainTitle->setStyleSheet("font-weight: bold;");
	serverLayout->addRow(mainTitle);

	auto mainDescription = new QLabel(QString::fromUtf8(obs_module_text("SettingsMainCanvasDescription")));
	//	mainTitle->setStyleSheet(QString::fromUtf8("font-weight: bold;"));
	serverLayout->addRow(mainDescription);

	serverGroup->setLayout(serverLayout);

	mainOutputsLayout->addRow(serverGroup);

	mainOutputsPage->setLayout(mainOutputsLayout);

	verticalOutputsLayout = new QFormLayout;
	verticalOutputsLayout->setContentsMargins(9, 2, 9, 9);
	verticalOutputsLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
	verticalOutputsLayout->setLabelAlignment(Qt::AlignRight | Qt::AlignTrailing | Qt::AlignVCenter);

	streaming_title_layout = new QHBoxLayout;
	streaming_title = new QLabel(QString::fromUtf8(obs_module_text("VerticalCanvas")));
	streaming_title->setStyleSheet(QString::fromUtf8("font-weight: bold;"));
	streaming_title_layout->addWidget(streaming_title, 0, Qt::AlignLeft);
	verticalAddButton = new QPushButton(QIcon(":/res/images/plus.svg"), QString::fromUtf8(obs_module_text("AddOutput")));
	verticalAddButton->setProperty("themeID", QVariant(QString::fromUtf8("addIconSmall")));
	verticalAddButton->setProperty("class", "icon-plus");

	connect(verticalAddButton, &QPushButton::clicked, [this] {
		QStringList otherNames;
		obs_data_array_enum(
			vertical_outputs,
			[](obs_data_t *data2, void *param) {
				((QStringList *)param)->append(QString::fromUtf8(obs_data_get_string(data2, "name")));
			},
			&otherNames);
		otherNames.removeDuplicates();
		auto outputDialog = new OutputDialog(this, otherNames);

		outputDialog->setWindowModality(Qt::WindowModal);
		outputDialog->setModal(true);

		if (outputDialog->exec() == QDialog::Accepted) {
			// create a new output
			if (!vertical_outputs)
				return;
			auto s = obs_data_create();
			obs_data_set_bool(s, "enabled", true);
			obs_data_set_string(s, "name", outputDialog->outputName.toUtf8().constData());
			obs_data_set_string(s, "stream_server", outputDialog->outputServer.toUtf8().constData());
			obs_data_set_string(s, "stream_key", outputDialog->outputKey.toUtf8().constData());
			obs_data_array_push_back(vertical_outputs, s);
			AddServer(verticalOutputsLayout, s, vertical_outputs);
			obs_data_release(s);
		}

		delete outputDialog;
	});

	streaming_title_layout->addWidget(verticalAddButton, 0, Qt::AlignRight);

	verticalOutputsLayout->addRow(streaming_title_layout);

	verticalOutputsPage->setLayout(verticalOutputsLayout);

	const auto version = new QLabel(QString::fromUtf8(obs_module_text("Version")) + " " + QString::fromUtf8(PROJECT_VERSION));

	auto buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);

	connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

	QHBoxLayout *bottomLayout = new QHBoxLayout;
	bottomLayout->addWidget(version, 1, Qt::AlignLeft);
	bottomLayout->addWidget(buttonBox, 0, Qt::AlignRight);

	QHBoxLayout *contentLayout = new QHBoxLayout;
	contentLayout->addWidget(listWidget);

	contentLayout->addWidget(settingsPages, 1);

	listWidget->connect(listWidget, &QListWidget::currentRowChanged, settingsPages, &QStackedWidget::setCurrentIndex);
	listWidget->setCurrentRow(0);

	QVBoxLayout *vlayout = new QVBoxLayout;
	vlayout->setContentsMargins(11, 11, 11, 11);
	vlayout->addLayout(contentLayout);
	vlayout->addLayout(bottomLayout);
	setLayout(vlayout);

	// Button connects for general page, clean this up in the future when we abstract pages
	connect(generalMainButton, &QPushButton::clicked, [this] { listWidget->setCurrentRow(1); });

	connect(generalVerticalButton, &QPushButton::clicked, [this] { listWidget->setCurrentRow(2); });
}

OBSBasicSettings::~OBSBasicSettings()
{
	if (vertical_outputs)
		obs_data_array_release(vertical_outputs);
	for (auto it = video_encoder_properties.begin(); it != video_encoder_properties.end(); it++)
		obs_properties_destroy(it->second);
	for (auto it = audio_encoder_properties.begin(); it != audio_encoder_properties.end(); it++)
		obs_properties_destroy(it->second);
}

QIcon OBSBasicSettings::GetGeneralIcon() const
{
	return listWidget->item(0)->icon();
}

QIcon OBSBasicSettings::GetAppearanceIcon() const
{
	return QIcon();
}

QIcon OBSBasicSettings::GetStreamIcon() const
{
	return listWidget->item(1)->icon();
}

QIcon OBSBasicSettings::GetOutputIcon() const
{
	return QIcon();
}

QIcon OBSBasicSettings::GetAudioIcon() const
{
	return QIcon();
}

QIcon OBSBasicSettings::GetVideoIcon() const
{
	return QIcon();
}

QIcon OBSBasicSettings::GetHotkeysIcon() const
{
	return QIcon();
}

QIcon OBSBasicSettings::GetAccessibilityIcon() const
{
	return QIcon();
}

QIcon OBSBasicSettings::GetAdvancedIcon() const
{
	return QIcon();
}

void OBSBasicSettings::SetGeneralIcon(const QIcon &icon)
{
	listWidget->item(0)->setIcon(icon);
}

void OBSBasicSettings::SetAppearanceIcon(const QIcon &icon)
{
	UNUSED_PARAMETER(icon);
}

void OBSBasicSettings::SetStreamIcon(const QIcon &icon)
{
	listWidget->item(1)->setIcon(icon);
	listWidget->item(2)->setIcon(icon);
	generalVerticalButton->setIcon(icon);
	generalMainButton->setIcon(icon);
}

void OBSBasicSettings::SetOutputIcon(const QIcon &icon)
{
	UNUSED_PARAMETER(icon);
	//listWidget->item(2)->setIcon(icon);
}

void OBSBasicSettings::SetAudioIcon(const QIcon &icon)
{
	UNUSED_PARAMETER(icon);
}

void OBSBasicSettings::SetVideoIcon(const QIcon &icon)
{
	UNUSED_PARAMETER(icon);
}

void OBSBasicSettings::SetHotkeysIcon(const QIcon &icon)
{
	UNUSED_PARAMETER(icon);
}

void OBSBasicSettings::SetAccessibilityIcon(const QIcon &icon)
{
	UNUSED_PARAMETER(icon);
}

void OBSBasicSettings::SetAdvancedIcon(const QIcon &icon)
{
	UNUSED_PARAMETER(icon);
}

void OBSBasicSettings::DestroyProperties(std::map<QWidget *, obs_properties_t *> &map, QWidget *key)
{
	auto it = map.find(key);
	if (it == map.end())
		return;
	for (auto property = obs_properties_first(it->second); property; obs_property_next(&property))
		encoder_property_widgets.erase(property);
	obs_properties_destroy(it->second);
	map.erase(it);
}

void OBSBasicSettings::AddServer(QFormLayout *outputsLayout, obs_data_t *settings, obs_data_array_t *outputs)
{
	auto serverGroup = new QGroupBox;
	connect(serverGroup, &QObject::destroyed, &rowGuard, [this, serverGroup] {
		DestroyProperties(video_encoder_properties, serverGroup);
		DestroyProperties(audio_encoder_properties, serverGroup);
	});
	serverGroup->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
	serverGroup->setProperty("altColor", QVariant(true));
	serverGroup->setProperty("customTitle", QVariant(true));
	serverGroup->setStyleSheet(
		QString("QGroupBox[altColor=\"true\"]{background-color: %1;} QGroupBox[customTitle=\"true\"]{padding-top: 4px;}")
			.arg(palette().color(QPalette::ColorRole::Mid).name(QColor::HexRgb)));

	auto serverLayout = new QFormLayout;
	serverLayout->setContentsMargins(9, 2, 9, 2);

	serverLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
	serverLayout->setLabelAlignment(Qt::AlignRight | Qt::AlignTrailing | Qt::AlignVCenter);

	// Title
	auto server_title_layout = new QHBoxLayout;

	auto platformIconLabel = new QLabel;
	auto platformIcon =
		ConfigUtils::getPlatformIconFromEndpoint(QString::fromUtf8(obs_data_get_string(settings, "stream_server")));
	platformIconLabel->setPixmap(platformIcon.pixmap(36, 36));
	server_title_layout->addWidget(platformIconLabel, 0);

	const bool expanded = obs_data_get_bool(settings, "expanded");

	auto streaming_title = new QToolButton;
	streaming_title->setText(QString::fromUtf8(obs_data_get_string(settings, "name")));
	streaming_title->setStyleSheet(QString("QToolButton{background-color: %1;font-weight: bold;border: none;}")
					       .arg(palette().color(QPalette::ColorRole::Mid).name(QColor::HexRgb)));
	streaming_title->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	streaming_title->setArrowType(expanded ? Qt::ArrowType::DownArrow : Qt::ArrowType::RightArrow);
	streaming_title->setCheckable(true);
	streaming_title->setChecked(expanded);
	server_title_layout->addWidget(streaming_title, 1, Qt::AlignLeft);

	// Advanced settings
	const bool advanced = obs_data_get_bool(settings, "advanced");
	auto advancedGroup = new QGroupBox;
	advancedGroup->setContentsMargins(0, 4, 0, 0);

	advancedGroup->setProperty("customTitle", QVariant(true));
	advancedGroup->setStyleSheet(
		"QGroupBox[customTitle=\"true\"]::title { subcontrol-origin: margin; subcontrol-position: top right; padding: 12px 18px 0 0; }"
		"QGroupBox[customTitle=\"true\"] { padding-top: 4px; padding-bottom: 0;}");
	if (!expanded)
		advancedGroup->setVisible(false);

	auto advancedGroupLayout = new QVBoxLayout;
	advancedGroup->setLayout(advancedGroupLayout);

	// Tab widget
	// 1 = bg for active tab + pane, 2 = inactive tabs, 3 = tab text colour, 4 = border colour for pane
	auto tabStyles =
		QString("QTabWidget::pane {  background: %1; border-bottom-left-radius: 4px; border-bottom-right-radius: 4px; border-top-right-radius: 4px; margin-top: -1px; padding-top: 8px; border: 1px solid %4; } QTabWidget::tab-bar { margin-bottom: 0; padding-bottom: 0; border-color: %4; } QTabBar::tab { color: %3; padding: 10px; margin-bottom: 0; border: 1px solid %4; } QTabBar::tab:selected { background: %1; font-weight: bold; border-bottom: none; } QTabBar::tab:!selected { background: %2; }")
			.arg(palette().color(QPalette::ColorRole::Mid).name(QColor::HexRgb),
			     palette().color(QPalette::ColorRole::Light).name(QColor::HexRgb),
			     palette().color(QPalette::ColorRole::Text).name(QColor::HexRgb),
			     palette().color(QPalette::ColorRole::Light).name(QColor::HexRgb));

	auto advancedTabWidget = new QTabWidget;
	advancedTabWidget->setContentsMargins(0, 0, 0, 0);
	advancedTabWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	advancedTabWidget->setStyleSheet(tabStyles);
	//	advancedTabWidget->setStyleSheet("QTabWidget::tab-bar { border: 1px solid gray; }"
	//									 "QTabBar::tab { background: gray; color: white; padding: 10px; }"
	//									 "QTabBar::tab:selected { background: lightgray; }"
	//									 "QTabWidget::pane { border: none; background: pink; }");

	//	auto pageStyle = QString("QWidget[page=\"true\"] { border: 1px solid %1; padding-top: 0; margin-top: 0; }")
	//					.arg(QPalette().color(QPalette::ColorRole::Mid).name(QColor::HexRgb));
	//
	auto videoPage = new QWidget;
	videoPage->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	//	videoPage->setStyleSheet(pageStyle);
	//	videoPage->setProperty("page", true);
	auto videoPageLayout = new QFormLayout;
	videoPage->setLayout(videoPageLayout);

	auto audioPage = new QWidget;
	audioPage->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	//	audioPage->setStyleSheet(pageStyle);
	//	audioPage->setProperty("page", true);
	auto audioPageLayout = new QFormLayout;
	audioPage->setLayout(audioPageLayout);

	const bool main = outputsLayout == mainOutputsLayout;

	// VIDEO ENCODER
	auto videoEncoder = new QComboBox;
	videoEncoder->addItem(QString::fromUtf8(obs_module_text(main ? "MainEncoder" : "VerticalEncoder")),
			      QVariant(QString::fromUtf8("")));

	videoEncoder->setCurrentIndex(0);
	videoPageLayout->addRow(QString::fromUtf8(obs_module_text("VideoEncoder")), videoEncoder);

	bool allEmpty = false;
	QComboBox *videoEncoderIndex = nullptr;
	if (main) {
		videoEncoderIndex = new QComboBox;
		for (int i = 0; i < MAX_OUTPUT_VIDEO_ENCODERS; i++) {
			QString settingName = QString::fromUtf8("video_encoder_description") + QString::number(i);
			auto description = obs_data_get_string(main_settings, settingName.toUtf8().constData());
			if (!description || description[0] == '\0') {
				if (i != 0 && !allEmpty) {
					break;
				}
				allEmpty = true;
			}
			videoEncoderIndex->addItem(QString::number(i + 1) + " " + description);
		}
		videoEncoderIndex->setCurrentIndex((int)obs_data_get_int(settings, "video_encoder_index"));

		connect(videoEncoderIndex, &QComboBox::currentIndexChanged, [videoEncoderIndex, settings] {
			if (videoEncoderIndex->currentIndex() >= 0)
				obs_data_set_int(settings, "video_encoder_index", videoEncoderIndex->currentIndex());
		});
		videoPageLayout->addRow(QString::fromUtf8(obs_module_text("VideoEncoderIndex")), videoEncoderIndex);

		if (videoEncoderIndex->currentIndex() <= 0 &&
		    !config_get_bool(obs_frontend_get_profile_config(), "Stream1", "EnableMultitrackVideo"))
			videoPageLayout->setRowVisible(videoEncoderIndex, false);
	}

	auto videoEncoderGroup = new QWidget();
	videoEncoderGroup->setProperty("altColor", QVariant(true));
	auto videoEncoderGroupLayout = new QFormLayout();
	videoEncoderGroup->setLayout(videoEncoderGroupLayout);
	videoPageLayout->addRow(videoEncoderGroup);

	struct obs_video_info ovi;
	obs_get_video_info(&ovi);
	double fps = ovi.fps_den > 0 ? (double)ovi.fps_num / (double)ovi.fps_den : 0.0;
	auto fpsDivisor = new QComboBox;
	auto frd = obs_data_get_int(settings, "frame_rate_divisor");
	for (int i = 1; i <= 10; i++) {
		if (i == 1) {
			fpsDivisor->addItem(QString::number(fps, 'g', 3) + " " + QString::fromUtf8(obs_module_text("Original")), i);
			fpsDivisor->setCurrentIndex(0);
		} else {
			fpsDivisor->addItem(QString::number(fps / i, 'g', 3), i);
			if (frd == i) {
				fpsDivisor->setCurrentIndex(fpsDivisor->count() - 1);
			}
		}
	}
	connect(fpsDivisor, &QComboBox::currentIndexChanged,
		[fpsDivisor, settings] { obs_data_set_int(settings, "frame_rate_divisor", fpsDivisor->currentData().toInt()); });

	videoEncoderGroupLayout->addRow(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Video.FPS")), fpsDivisor);
	//obs_encoder_get_frame_rate_divisor

	auto scale = new QGroupBox(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Output.Adv.Rescale")));
	scale->setCheckable(true);
	scale->setChecked(obs_data_get_bool(settings, "scale"));

	connect(scale, &QGroupBox::toggled, [scale, settings] { obs_data_set_bool(settings, "scale", scale->isChecked()); });

	auto scaleLayout = new QFormLayout();
	scale->setLayout(scaleLayout);

	auto downscale = new QComboBox;

	auto downscale_type = obs_data_get_int(settings, "scale_type");
	if (downscale_type == OBS_SCALE_DISABLE) {
		downscale_type = OBS_SCALE_BILINEAR;
		obs_data_set_int(settings, "scale_type", downscale_type);
	}
	downscale->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Video.DownscaleFilter.Bilinear")),
			   OBS_SCALE_BILINEAR);
	if (downscale_type == OBS_SCALE_BILINEAR)
		downscale->setCurrentIndex(0);
	downscale->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Video.DownscaleFilter.Area")),
			   OBS_SCALE_AREA);
	if (downscale_type == OBS_SCALE_AREA)
		downscale->setCurrentIndex(1);
	downscale->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Video.DownscaleFilter.Bicubic")),
			   OBS_SCALE_BICUBIC);
	if (downscale_type == OBS_SCALE_BICUBIC)
		downscale->setCurrentIndex(2);
	downscale->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Video.DownscaleFilter.Lanczos")),
			   OBS_SCALE_LANCZOS);
	if (downscale_type == OBS_SCALE_LANCZOS)
		downscale->setCurrentIndex(3);

	connect(downscale, &QComboBox::currentIndexChanged,
		[downscale, settings] { obs_data_set_int(settings, "scale_type", downscale->currentData().toInt()); });

	scaleLayout->addRow(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Video.DownscaleFilter")), downscale);

	auto resolution = new QComboBox;
	resolution->setEditable(true);
	if (main) {
		resolution->addItem("1280x720");
		resolution->addItem("1920x1080");
		resolution->addItem("2560x1440");
	} else {
		resolution->addItem("720x1280");
		resolution->addItem("1080x1920");
		resolution->addItem("1440x2560");
	}
	resolution->setCurrentText(QString::number(obs_data_get_int(settings, "width")) + "x" +
				   QString::number(obs_data_get_int(settings, "height")));
	if (resolution->currentText() == "0x0")
		resolution->setCurrentText(QString::number(ovi.output_width) + "x" + QString::number(ovi.output_height));

	connect(resolution, &QComboBox::currentTextChanged, [settings, resolution] {
		const auto res = resolution->currentText();
		uint32_t width, height;
		if (sscanf(res.toUtf8().constData(), "%dx%d", &width, &height) == 2 && width > 0 && height > 0) {
			obs_data_set_int(settings, "width", width);
			obs_data_set_int(settings, "height", height);
		}
	});

	scaleLayout->addRow(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Video.ScaledResolution")), resolution);

	videoEncoderGroupLayout->addRow(scale);

	// encoder properties can be slow to query, so they are only built for outputs that show them
	auto showsProperties = [settings] {
		return obs_data_get_bool(settings, "expanded") && obs_data_get_bool(settings, "advanced");
	};
	connect(videoEncoder, &QComboBox::currentIndexChanged,
		[this, serverGroup, advancedGroupLayout, videoPageLayout, videoEncoder, videoEncoderIndex, videoEncoderGroup,
		 videoEncoderGroupLayout, settings, videoPage, main, showsProperties] {
			auto encoder_string = videoEncoder->currentData().toString().toUtf8();
			auto encoder = encoder_string.constData();
			const bool encoder_changed = strcmp(obs_data_get_string(settings, "video_encoder"), encoder) != 0;
			if (encoder_changed)
				obs_data_set_string(settings, "video_encoder", encoder);
			if (!encoder || encoder[0] == '\0') {
				if (!videoEncoderIndex) {
				} else if (config_get_bool(obs_frontend_get_profile_config(), "Stream1", "EnableMultitrackVideo")) {
					videoPageLayout->setRowVisible(videoEncoderIndex, true);
				} else {
					videoPageLayout->setRowVisible(videoEncoderIndex, false);
					if (videoEncoderIndex->currentIndex() != 0)
						videoEncoderIndex->setCurrentIndex(0);
				}
				videoEncoderGroup->setVisible(false);
			} else {
				if (videoEncoderIndex)
					videoPageLayout->setRowVisible(videoEncoderIndex, false);
				if (!videoEncoderGroup->isVisibleTo(videoPage))
					videoEncoderGroup->setVisible(true);
				DestroyProperties(video_encoder_properties, serverGroup);
				for (int i = videoEncoderGroupLayout->rowCount() - 1; i >= 2; i--) {
					videoEncoderGroupLayout->removeRow(i);
				}
				if (!showsProperties())
					return;
				auto ves = encoder_changed ? nullptr : obs_data_get_obj(settings, "video_encoder_settings");
				if (!ves) {
					auto defaults = obs_encoder_defaults(encoder);
					if (defaults) {
						ves = obs_data_get_defaults(defaults);
						obs_data_release(defaults);
					} else {
						ves = obs_data_create();
					}
					obs_data_set_obj(settings, "video_encoder_settings", ves);
				}
				auto stream_encoder_properties = obs_get_encoder_properties(encoder);
				video_encoder_properties[serverGroup] = stream_encoder_properties;

				obs_property_t *property = obs_properties_first(stream_encoder_properties);
				while (property) {
					AddProperty(stream_encoder_properties, property, ves, videoEncoderGroupLayout);
					obs_property_next(&property);
				}
				obs_data_release(ves);
			}
		});

	const char *current_type = obs_data_get_string(settings, "video_encoder");
	const char *type;
	size_t idx = 0;
	while (obs_enum_encoder_types(idx++, &type)) {
		if (obs_get_encoder_type(type) != OBS_ENCODER_VIDEO)
			continue;
		uint32_t caps = obs_get_encoder_caps(type);
		if ((caps & (OBS_ENCODER_CAP_DEPRECATED | OBS_ENCODER_CAP_INTERNAL)) != 0)
			continue;
		const char *codec = obs_get_encoder_codec(type);
		if (astrcmpi(codec, "h264") != 0 && astrcmpi(codec, "hevc") != 0 && astrcmpi(codec, "av1") != 0)
			continue;
		videoEncoder->addItem(QString::fromUtf8(obs_encoder_get_display_name(type)), QVariant(QString::fromUtf8(type)));
		if (strcmp(type, current_type) == 0)
			videoEncoder->setCurrentIndex(videoEncoder->count() - 1);
	}
	if (videoEncoder->currentIndex() <= 0)
		videoEncoderGroup->setVisible(false);

	auto audioEncoder = new QComboBox;
	audioPageLayout->addRow(QString::fromUtf8(obs_module_text("AudioEncoder")), audioEncoder);

	auto audioTrack = new QComboBox;
	for (int i = 0; i < 6; i++) {
		auto trackConfigName = QString::fromUtf8("Track") + QString::number(i + 1) + QString::fromUtf8("Name");
		auto trackName = QString::fromUtf8(
			config_get_string(obs_frontend_get_profile_config(), "AdvOut", trackConfigName.toUtf8().constData()));
		if (trackName.isEmpty()) {
			auto trackTranslationName =
				QString::fromUtf8("Basic.Settings.Output.Adv.Audio.Track") + QString::number(i + 1);
			trackName = QString::fromUtf8(obs_frontend_get_locale_string(trackTranslationName.toUtf8().constData()));
		}
		if (trackName.isEmpty())
			trackName = QString::number(i + 1);
		audioTrack->addItem(trackName);
	}
	audioTrack->setCurrentIndex((int)obs_data_get_int(settings, "audio_track"));
	connect(audioTrack, &QComboBox::currentIndexChanged, [audioTrack, settings] {
		if (audioTrack->currentIndex() >= 0)
			obs_data_set_int(settings, "audio_track", audioTrack->currentIndex());
	});
	audioPageLayout->addRow(QString::fromUtf8(obs_module_text("AudioTrack")), audioTrack);

	auto audioEncoderGroup = new QWidget();
	audioEncoderGroup->setProperty("altColor", QVariant(true));
	auto audioEncoderGroupLayout = new QFormLayout();
	audioEncoderGroup->setLayout(audioEncoderGroupLayout);
	audioPageLayout->addRow(audioEncoderGroup);

	int audio_encoder_index = 0;
	current_type = obs_data_get_string(settings, "audio_encoder");
	idx = 0;
	while (obs_enum_encoder_types(idx++, &type)) {
		if (obs_get_encoder_type(type) != OBS_ENCODER_AUDIO)
			continue;
		uint32_t caps = obs_get_encoder_caps(type);
		if ((caps & (OBS_ENCODER_CAP_DEPRECATED | OBS_ENCODER_CAP_INTERNAL)) != 0)
			continue;
		const char *codec = obs_get_encoder_codec(type);
		if (astrcmpi(codec, "aac") != 0 && astrcmpi(codec, "opus") != 0)
			continue;
		audioEncoder->addItem(QString::fromUtf8(obs_encoder_get_display_name(type)), QVariant(QString::fromUtf8(type)));
		if (strcmp(type, current_type) == 0)
			audio_encoder_index = audioEncoder->count() - 1;
	}

	connect(audioEncoder, &QComboBox::currentIndexChanged,
		[this, serverGroup, advancedGroupLayout, audioPageLayout, audioEncoder, audioEncoderGroup, audioEncoderGroupLayout,
		 audioTrack, settings, audioPage, showsProperties] {
			auto encoder_string = audioEncoder->currentData().toString().toUtf8();
			auto encoder = encoder_string.constData();
			const bool encoder_changed = !encoder_string.isEmpty() &&
						     strcmp(obs_data_get_string(settings, "audio_encoder"), encoder) != 0;
			if (encoder_changed)
				obs_data_set_string(settings, "audio_encoder", encoder);

			DestroyProperties(audio_encoder_properties, serverGroup);
			for (int i = audioEncoderGroupLayout->rowCount() - 1; i >= 0; i--) {
				audioEncoderGroupLayout->removeRow(i);
			}
			if (!showsProperties())
				return;
			auto aes = encoder_changed ? nullptr : obs_data_get_obj(settings, "audio_encoder_settings");
			if (!aes) {
				auto defaults = obs_encoder_defaults(encoder);
				if (defaults) {
					aes = obs_data_get_defaults(defaults);
					obs_data_release(defaults);
				} else {
					aes = obs_data_create();
				}
				obs_data_set_obj(settings, "audio_encoder_settings", aes);
			}
			auto stream_encoder_properties = obs_get_encoder_properties(encoder);
			audio_encoder_properties[serverGroup] = stream_encoder_properties;

			obs_property_t *property = obs_properties_first(stream_encoder_properties);
			while (property) {
				AddProperty(stream_encoder_properties, property, aes, audioEncoderGroupLayout);
				obs_property_next(&property);
			}
			obs_data_release(aes);
		});

	if (audio_encoder_index == audioEncoder->currentIndex())
		audioEncoder->setCurrentIndex(-1);
	audioEncoder->setCurrentIndex(audio_encoder_index);

	auto loadProperties = [this, serverGroup, videoEncoder, audioEncoder, showsProperties] {
		if (!showsProperties())
			return;
		if (!video_encoder_properties.count(serverGroup))
			emit videoEncoder->currentIndexChanged(videoEncoder->currentIndex());
		if (!audio_encoder_properties.count(serverGroup))
			emit audioEncoder->currentIndexChanged(audioEncoder->currentIndex());
	};

	auto advancedButton = new QCheckBox(QString::fromUtf8(obs_module_text("EditEncoderSettings")));
	advancedButton->setCheckable(true);
	advancedButton->setChecked(advanced);
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
	connect(advancedButton, &QCheckBox::checkStateChanged, [advancedButton, advancedTabWidget, settings, loadProperties] {
#else
	connect(advancedButton, &QCheckBox::stateChanged, [advancedButton, advancedTabWidget, settings, loadProperties] {
#endif
		const bool is_advanced = advancedButton->isChecked();
		advancedTabWidget->setVisible(is_advanced);
		obs_data_set_bool(settings, "advanced", is_advanced);
		loadProperties();
	});

	advancedGroupLayout->addWidget(advancedButton);

	connect(streaming_title, &QToolButton::toggled, [advancedGroup, streaming_title, settings, loadProperties](bool checked) {
		advancedGroup->setVisible(checked);
		obs_data_set_bool(settings, "expanded", checked);
		loadProperties();
		streaming_title->setArrowType(checked ? Qt::ArrowType::DownArrow : Qt::ArrowType::RightArrow);
	});

	// Hook up
	advancedTabWidget->addTab(videoPage, QString::fromUtf8(obs_module_text("VideoEncoderSettings")));
	advancedTabWidget->addTab(audioPage, QString::fromUtf8(obs_module_text("AudioEncoderSettings")));
	advancedGroupLayout->addWidget(advancedTabWidget, 1);
	advancedTabWidget->setVisible(advanced);

	// Remove button
	auto removeButton =
		new QPushButton(QIcon(":/res/images/minus.svg"), QString::fromUtf8(obs_frontend_get_locale_string("Remove")));
	removeButton->setProperty("themeID", QVariant(QString::fromUtf8("removeIconSmall")));
	removeButton->setProperty("class", "icon-minus");
	connect(removeButton, &QPushButton::clicked, [this, outputsLayout, serverGroup, settings, outputs] {
		outputsLayout->removeWidget(serverGroup);
		RemoveWidget(serverGroup);
		auto count = obs_data_array_count(outputs);
		for (size_t i = 0; i < count; i++) {
			auto item = obs_data_array_item(outputs, i);
			if (item == settings) {
				obs_data_array_erase(outputs, i);
				obs_data_release(item);
				break;
			}
			obs_data_release(item);
		}
	});

	// Edit button
	auto editButton = new QPushButton(QString::fromUtf8(obs_module_text("EditServerSettings")));
	editButton->setProperty("themeID", "configIconSmall");
	editButton->setProperty("class", "icon-gear");

	connect(editButton, &QPushButton::clicked, [this, settings, outputs] {
		QStringList otherNames;
		obs_data_array_enum(
			outputs,
			[](obs_data_t *data2, void *param) {
				((QStringList *)param)->append(QString::fromUtf8(obs_data_get_string(data2, "name")));
			},
			&otherNames);
		otherNames.removeDuplicates();
		otherNames.removeOne(QString::fromUtf8(obs_data_get_string(settings, "name")));
		auto outputDialog = new OutputDialog(this, obs_data_get_string(settings, "name"),
						     obs_data_get_string(settings, "stream_server"),
						     obs_data_get_string(settings, "stream_key"), otherNames);

		outputDialog->setWindowModality(Qt::WindowModal);
		outputDialog->setModal(true);

		if (outputDialog->exec() == QDialog::Accepted) { // edit an output
			if (!settings)
				return;

			if (outputs == vertical_outputs)
				obs_data_set_bool(settings, "enabled", true);
			// Set the info from the output dialog
			obs_data_set_string(settings, "name", outputDialog->outputName.toUtf8().constData());
			obs_data_set_string(settings, "stream_server", outputDialog->outputServer.toUtf8().constData());
			obs_data_set_string(settings, "stream_key", outputDialog->outputKey.toUtf8().constData());

			// Reload
			LoadSettings(main_settings);
			LoadVerticalSettings(false);
		}

		delete outputDialog;
	});

	// Buttons to layout
	server_title_layout->addWidget(editButton, 0, Qt::AlignRight);
	server_title_layout->addWidget(removeButton, 0, Qt::AlignRight);

	serverLayout->addRow(server_title_layout);

	serverLayout->addRow(advancedGroup);

	serverGroup->setLayout(serverLayout);

	outputsLayout->addRow(serverGroup);
}

void OBSBasicSettings::LoadVerticalSettings(bool load)
{
	while (verticalOutputsLayout->rowCount() > 1) {
		verticalOutputsLayout->removeRow(1);
	}
	if (load) {
		auto ph = obs_get_proc_handler();
		struct calldata cd;
		calldata_init(&cd);
		const bool hasVertical = proc_handler_call(ph, "vertical_get_stream_settings", &cd);
		// Only show the vertical canvas options when Vertical is installed
		listWidget->item(2)->setHidden(!hasVertical);
		generalVerticalButton->setVisible(hasVertical);
		if (!hasVertical) {
			calldata_free(&cd);
			return;
		}
		if (vertical_outputs)
			obs_data_array_release(vertical_outputs);
		vertical_outputs = (obs_data_array_t *)calldata_ptr(&cd, "outputs");
		calldata_free(&cd);
	}
	obs_data_array_enum(
		vertical_outputs,
		[](obs_data_t *data2, void *param) {
			auto d = (OBSBasicSettings *)param;
			d->AddServer(d->verticalOutputsLayout, data2, d->vertical_outputs);
		},
		this);
}

void OBSBasicSettings::SaveVerticalSettings()
{
	if (!vertical_outputs)
		return;
	auto ph = obs_get_proc_handler();
	struct calldata cd;
	calldata_init(&cd);
	calldata_set_ptr(&cd, "outputs", vertical_outputs);
	proc_handler_call(ph, "vertical_set_stream_settings", &cd);
	calldata_free(&cd);
}

void OBSBasicSettings::LoadSettings(obs_data_t *settings)
{
	while (mainOutputsLayout->rowCount() > 2) {
		mainOutputsLayout->removeRow(2);
	}
	main_settings = settings;
	auto outputs = obs_data_get_array(settings, "outputs");
	obs_data_array_enum(
		outputs,
		[](obs_data_t *data2, void *param) {
			auto d = (OBSBasicSettings *)param;
			auto outputs2 = obs_data_get_array(d->main_settings, "outputs");
			d->AddServer(d->mainOutputsLayout, data2, outputs2);
			obs_data_array_release(outputs2);
		},
		this);
	obs_data_array_release(outputs);
}

void OBSBasicSettings::AddProperty(obs_properties_t *properties, obs_property_t *property, obs_data_t *settings,
				   QFormLayout *layout)
{
	obs_property_type type = obs_property_get_type(property);
	if (type == OBS_PROPERTY_BOOL) {
		auto widget = new QCheckBox(QString::fromUtf8(obs_property_description(property)));
		widget->setChecked(obs_data_get_bool(settings, obs_property_name(property)));
		layout->addWidget(widget);
		if (!obs_property_visible(property)) {
			widget->setVisible(false);
			int row = 0;
			layout->getWidgetPosition(widget, &row, nullptr);
			auto item = layout->itemAt(row, QFormLayout::LabelRole);
			if (item) {
				auto w = item->widget();
				if (w)
					w->setVisible(false);
			}
		}
		encoder_property_widgets[property] = widget;
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
		connect(widget, &QCheckBox::checkStateChanged, [this, properties, property, settings, widget, layout] {
#else
		connect(widget, &QCheckBox::stateChanged, [this, properties, property, settings, widget, layout] {
#endif
			obs_data_set_bool(settings, obs_property_name(property), widget->isChecked());
			if (obs_property_modified(property, settings)) {
				RefreshProperties(properties, layout);
			}
		});
	} else if (type == OBS_PROPERTY_INT) {
		auto widget = new QSpinBox();
		widget->setEnabled(obs_property_enabled(property));
		widget->setMinimum(obs_property_int_min(property));
		widget->setMaximum(obs_property_int_max(property));
		widget->setSingleStep(obs_property_int_step(property));
		widget->setValue((int)obs_data_get_int(settings, obs_property_name(property)));
		widget->setToolTip(QString::fromUtf8(obs_property_long_description(property)));
		widget->setSuffix(QString::fromUtf8(obs_property_int_suffix(property)));
		auto label = new QLabel(QString::fromUtf8(obs_property_description(property)));
		layout->addRow(label, widget);
		if (!obs_property_visible(property)) {
			widget->setVisible(false);
			label->setVisible(false);
		}
		encoder_property_widgets[property] = widget;
		connect(widget, &QSpinBox::valueChanged, [this, properties, property, settings, widget, layout] {
			obs_data_set_int(settings, obs_property_name(property), widget->value());
			if (obs_property_modified(property, settings)) {
				RefreshProperties(properties, layout);
			}
		});
	} else if (type == OBS_PROPERTY_FLOAT) {
		auto widget = new QDoubleSpinBox();
		widget->setEnabled(obs_property_enabled(property));
		widget->setMinimum(obs_property_float_min(property));
		widget->setMaximum(obs_property_float_max(property));
		widget->setSingleStep(obs_property_float_step(property));
		widget->setValue(obs_data_get_double(settings, obs_property_name(property)));
		widget->setToolTip(QString::fromUtf8(obs_property_long_description(property)));
		widget->setSuffix(QString::fromUtf8(obs_property_float_suffix(property)));
		auto label = new QLabel(QString::fromUtf8(obs_property_description(property)));
		layout->addRow(label, widget);
		if (!obs_property_visible(property)) {
			widget->setVisible(false);
			label->setVisible(false);
		}
		encoder_property_widgets[property] = widget;
		connect(widget, &QDoubleSpinBox::valueChanged, [this, properties, property, settings, widget, layout] {
			obs_data_set_double(settings, obs_property_name(property), widget->value());
			if (obs_property_modified(property, settings)) {
				RefreshProperties(properties, layout);
			}
		});
	} else if (type == OBS_PROPERTY_TEXT) {
		obs_text_type text_type = obs_property_text_type(property);
		if (text_type == OBS_TEXT_MULTILINE) {
			auto widget = new QPlainTextEdit;
			widget->document()->setDefaultStyleSheet("font { white-space: pre; }");
			widget->setTabStopDistance(40);
			widget->setPlainText(QString::fromUtf8(obs_data_get_string(settings, obs_property_name(property))));
			auto label = new QLabel(QString::fromUtf8(obs_property_description(property)));
			layout->addRow(label, widget);
			if (!obs_property_visible(property)) {
				widget->setVisible(false);
				label->setVisible(false);
			}
			encoder_property_widgets[property] = widget;
			connect(widget, &QPlainTextEdit::textChanged, [this, properties, property, settings, widget, layout] {
				obs_data_set_string(settings, obs_property_name(property), widget->toPlainText().toUtf8());
				if (obs_property_modified(property, settings)) {
					RefreshProperties(properties, layout);
				}
			});
		} else {
			auto widget = new QLineEdit();
			widget->setText(QString::fromUtf8(obs_data_get_string(settings, obs_property_name(property))));
			if (text_type == OBS_TEXT_PASSWORD)
				widget->setEchoMode(QLineEdit::Password);
			auto label = new QLabel(QString::fromUtf8(obs_property_description(property)));
			layout->addRow(label, widget);
			if (!obs_property_visible(property)) {
				widget->setVisible(false);
				label->setVisible(false);
			}
			encoder_property_widgets[property] = widget;
			if (text_type != OBS_TEXT_INFO) {
				connect(widget, &QLineEdit::textChanged, [this, properties, property, settings, widget, layout] {
					obs_data_set_string(settings, obs_property_name(property), widget->text().toUtf8());
					if (obs_property_modified(property, settings)) {
						RefreshProperties(properties, layout);
					}
				});
			}
		}
	} else if (type == OBS_PROPERTY_LIST) {
		auto widget = new QComboBox();
		widget->setMaxVisibleItems(40);
		widget->setToolTip(QString::fromUtf8(obs_property_long_description(property)));
		auto list_type = obs_property_list_type(property);
		obs_combo_format format = obs_property_list_format(property);

		size_t count = obs_property_list_item_count(property);
		for (size_t i = 0; i < count; i++) {
			QVariant var;
			if (format == OBS_COMBO_FORMAT_INT) {
				long long val = obs_property_list_item_int(property, i);
				var = QVariant::fromValue<long long>(val);

			} else if (format == OBS_COMBO_FORMAT_FLOAT) {
				double val = obs_property_list_item_float(property, i);
				var = QVariant::fromValue<double>(val);

			} else if (format == OBS_COMBO_FORMAT_STRING) {
				var = QByteArray(obs_property_list_item_string(property, i));
			}
			widget->addItem(QString::fromUtf8(obs_property_list_item_name(property, i)), var);
		}

		if (list_type == OBS_COMBO_TYPE_EDITABLE)
			widget->setEditable(true);

		auto name = obs_property_name(property);
		QVariant value;
		switch (format) {
		case OBS_COMBO_FORMAT_INT:
			value = QVariant::fromValue(obs_data_get_int(settings, name));
			break;
		case OBS_COMBO_FORMAT_FLOAT:
			value = QVariant::fromValue(obs_data_get_double(settings, name));
			break;
		case OBS_COMBO_FORMAT_STRING:
			value = QByteArray(obs_data_get_string(settings, name));
			break;
		default:;
		}

		if (format == OBS_COMBO_FORMAT_STRING && list_type == OBS_COMBO_TYPE_EDITABLE) {
			widget->lineEdit()->setText(value.toString());
		} else {
			auto idx = widget->findData(value);
			if (idx != -1)
				widget->setCurrentIndex(idx);
		}

		auto label = new QLabel(QString::fromUtf8(obs_property_description(property)));
		layout->addRow(label, widget);
		if (!obs_property_visible(property)) {
			widget->setVisible(false);
			label->setVisible(false);
		}
		encoder_property_widgets[property] = widget;
		switch (format) {
		case OBS_COMBO_FORMAT_INT:
			connect(widget, &QComboBox::currentIndexChanged, [this, properties, property, settings, widget, layout] {
				obs_data_set_int(settings, obs_property_name(property), widget->currentData().toInt());
				if (obs_property_modified(property, settings)) {
					RefreshProperties(properties, layout);
				}
			});
			break;
		case OBS_COMBO_FORMAT_FLOAT:
			connect(widget, &QComboBox::currentIndexChanged, [this, properties, property, settings, widget, layout] {
				obs_data_set_double(settings, obs_property_name(property), widget->currentData().toDouble());
				if (obs_property_modified(property, settings)) {
					RefreshProperties(properties, layout);
				}
			});
			break;
		case OBS_COMBO_FORMAT_STRING:
			if (list_type == OBS_COMBO_TYPE_EDITABLE) {
				connect(widget, &QComboBox::currentTextChanged,
					[this, properties, property, settings, widget, layout] {
						obs_data_set_string(settings, obs_property_name(property),
								    widget->currentText().toUtf8().constData());
						if (obs_property_modified(property, settings)) {
							RefreshProperties(properties, layout);
						}
					});
			} else {
				connect(widget, &QComboBox::currentIndexChanged,
					[this, properties, property, settings, widget, layout] {
						obs_data_set_string(settings, obs_property_name(property),
								    widget->currentData().toString().toUtf8().constData());
						if (obs_property_modified(property, settings)) {
							RefreshProperties(properties, layout);
						}
					});
			}
			break;
		default:;
		}
	} else {
		// OBS_PROPERTY_PATH
		// OBS_PROPERTY_COLOR
		// OBS_PROPERTY_BUTTON
		// OBS_PROPERTY_FONT
		// OBS_PROPERTY_EDITABLE_LIST
		// OBS_PROPERTY_FRAME_RATE
		// OBS_PROPERTY_GROUP
		// OBS_PROPERTY_COLOR_ALPHA
	}
	obs_property_modified(property, settings);
}

void OBSBasicSettings::RefreshProperties(obs_properties_t *properties, QFormLayout *layout)
{
	obs_property_t *property = obs_properties_first(properties);
	while (property) {
		auto it = encoder_property_widgets.find(property);
		auto widget = it != encoder_property_widgets.end() ? it->second : nullptr;
		auto visible = obs_property_visible(property);
		if (widget && widget->isVisible() != visible) {
			widget->setVisible(visible);
			int row = 0;
			layout->getWidgetPosition(widget, &row, nullptr);
			auto item = layout->itemAt(row, QFormLayout::LabelRole);
			if (item) {
				widget = item->widget();
				if (widget)
					widget->setVisible(visible);
			}
		}
		obs_property_next(&property);
	}
}
