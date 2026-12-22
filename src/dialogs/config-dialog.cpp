#include "../version.h"
#include "config-dialog.hpp"
#include "ffmpeg-output-dialog.hpp"
#include "obs-module.h"
#include "record-output-dialog.hpp"
#include "stream-output-dialog.hpp"
#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QCompleter>
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTabWidget>
#include <QTextEdit>
#include <QUrl>
#include <QSignalBlocker>
#include <src/docks/canvas-dock.hpp>
#include <src/utils/color.hpp>
#include <src/utils/widgets/focus-scroll-spinbox.hpp>
#include <sstream>
#include <util/config-file.h>
#include <util/dstr.h>
#include <util/platform.h>

#ifndef _WIN32
#include <dlfcn.h>
#endif
#include "name-dialog.hpp"

extern bool isTwitchServer(QString outputServer);
extern QTabBar *modesTabBar;

template<typename T> std::string to_string_with_precision(const T a_value, const int n = 6)
{
	std::ostringstream out;
	out.precision(n);
	out << std::fixed << a_value;
	return std::move(out).str();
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

OBSBasicSettings::OBSBasicSettings(QMainWindow *parent) : QDialog(parent)
{
	setMinimumWidth(983);
	setMinimumHeight(480);
	setWindowTitle(QString::fromUtf8(obs_module_text("AitumStreamSuiteSettings")));
	setSizeGripEnabled(true);

	const auto main_window = static_cast<QMainWindow *>(obs_frontend_get_main_window());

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
	listwidgetitem->setIcon(QIcon(QString::fromUtf8(":/settings/images/settings/output.svg")));
	listwidgetitem->setText(QString::fromUtf8(obs_module_text("Canvas")));

	listwidgetitem = new QListWidgetItem(listWidget);
	listwidgetitem->setIcon(QIcon(QString::fromUtf8(":/settings/images/settings/stream.svg")));
	listwidgetitem->setText(QString::fromUtf8(obs_module_text("Output")));

	listwidgetitem = new QListWidgetItem(listWidget);
	listwidgetitem->setIcon(main_window->property("defaultIcon").value<QIcon>());
	listwidgetitem->setText(QString::fromUtf8(obs_module_text("SetupTroubleshooter")));
	listwidgetitem->setHidden(true);

	listwidgetitem = new QListWidgetItem(listWidget);
	listwidgetitem->setIcon(main_window->property("defaultIcon").value<QIcon>());
	listwidgetitem->setText(QString::fromUtf8(obs_module_text("Help")));

	listwidgetitem = new QListWidgetItem(listWidget);
	listwidgetitem->setIcon(QIcon(QString::fromUtf8(":/aitum/media/aitum.png")));
	listwidgetitem->setText(QString::fromUtf8(obs_module_text("SupportButton")));

	listWidget->setCurrentRow(0);
	listWidget->setSpacing(1);

	auto settingsPages = new QStackedWidget;
	settingsPages->setContentsMargins(0, 0, 0, 0);
	settingsPages->setFrameShape(QFrame::NoFrame);
	settingsPages->setLineWidth(0);

	QWidget *generalPage = new QWidget;
	auto generalPageLayout = new QVBoxLayout;
	generalPage->setLayout(generalPageLayout);

	auto infoBox = new QGroupBox(QString::fromUtf8(obs_module_text("WelcomeTitle")));
	infoBox->setStyleSheet("padding-top: 12px");
	auto infoLayout = new QVBoxLayout;
	infoBox->setLayout(infoLayout);

	auto infoLabel = new QLabel(QString::fromUtf8(obs_module_text("WelcomeText")));
	infoLabel->setWordWrap(true);
	infoLayout->addWidget(infoLabel, 1);

	compactTabsCheckBox = new QCheckBox(QString::fromUtf8(obs_module_text("CompactTabs")));
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
	connect(compactTabsCheckBox, &QCheckBox::checkStateChanged, [this] {
#else
	connect(compactTabsCheckBox, &QCheckBox::stateChanged, [this] {
#endif
		if (compactTabsCheckBox->checkState() == Qt::PartiallyChecked) {
			return;
		}
		compactTabsCheckBox->setTristate(false);
		long long mode = 0;
		if (compactTabsCheckBox->checkState() == Qt::Checked) {
			mode = 1;
		} else if (compactTabsCheckBox->checkState() == Qt::Unchecked) {
			mode = 0;
		}
		for (int i = 0; i < modesTabBar->count(); i++) {
			auto d = modesTabBar->tabData(i);
			if (!d.isNull() && d.isValid() && !d.toString().isEmpty()) {
				std::string ss = "tab_show_";
				ss += d.toString().toUtf8().constData();
				obs_data_set_int(main_settings, ss.c_str(), mode);
			}
		}
	});

	auto buttonGroupBox = new QWidget();
	auto buttonLayout = new QHBoxLayout;
	buttonLayout->setSpacing(8);
	buttonLayout->setAlignment(Qt::AlignCenter);

	generalCanvasButton = new QToolButton();
	generalCanvasButton->setText(QString::fromUtf8(obs_module_text("SettingsCanvasButton")));
	generalCanvasButton->setIcon(QIcon(QString::fromUtf8(":/settings/images/settings/output.svg")));
	//generalCanvasButton->setIconSize(QSize(100, 100));

	generalOutputsButton = new QToolButton();
	generalOutputsButton->setText(QString::fromUtf8(obs_module_text("SettingsOutputsButton")));
	generalOutputsButton->setIcon(QIcon(QString::fromUtf8(":/settings/images/settings/stream.svg")));
	//generalOutputsButton->setIconSize(QSize(100, 100));

	generalHelpButton = new QToolButton();
	generalHelpButton->setText(QString::fromUtf8(obs_module_text("SettingsHelpButton")));
	generalHelpButton->setIcon(main_window->property("defaultIcon").value<QIcon>());
	//generalHelpButton->setIconSize(QSize(100, 100));

	generalSupportAitumButton = new QToolButton();
	generalSupportAitumButton->setText(QString::fromUtf8(obs_module_text("SupportButton")));
	generalSupportAitumButton->setIcon(QIcon(QString::fromUtf8(":/aitum/media/aitum.png")));
	//generalSupportAitumButton->setIconSize(QSize(100, 100));

	buttonLayout->addWidget(generalCanvasButton, 0);
	buttonLayout->addWidget(generalOutputsButton, 0);
	buttonLayout->addWidget(generalHelpButton, 0);
	buttonLayout->addWidget(generalSupportAitumButton, 0);

	buttonGroupBox->setLayout(buttonLayout);

	generalPageLayout->addWidget(infoBox, 0);
	generalPageLayout->addWidget(compactTabsCheckBox, 0);
	generalPageLayout->addWidget(buttonGroupBox, 1);

	QScrollArea *scrollArea = new QScrollArea;
	scrollArea->setWidget(generalPage);
	scrollArea->setWidgetResizable(true);
	scrollArea->setLineWidth(0);
	scrollArea->setFrameShape(QFrame::NoFrame);
	settingsPages->addWidget(scrollArea);

	auto canvasPage = new QGroupBox;
	canvasPage->setProperty("customTitle", QVariant(true));
	canvasPage->setStyleSheet(QString("QGroupBox[customTitle=\"true\"]{ padding-top: 4px;}"));
	canvasPage->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);

	scrollArea = new QScrollArea;
	scrollArea->setWidget(canvasPage);
	scrollArea->setWidgetResizable(true);
	scrollArea->setLineWidth(0);
	scrollArea->setFrameShape(QFrame::NoFrame);
	settingsPages->addWidget(scrollArea);

	auto outputsPage = new QGroupBox;
	outputsPage->setProperty("customTitle", QVariant(true));
	outputsPage->setStyleSheet(QString("QGroupBox[customTitle=\"true\"]{ padding-top: 4px;}"));
	outputsPage->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);

	scrollArea = new QScrollArea;
	scrollArea->setWidget(outputsPage);
	scrollArea->setWidgetResizable(true);
	scrollArea->setLineWidth(0);
	scrollArea->setFrameShape(QFrame::NoFrame);
	settingsPages->addWidget(scrollArea);

	troubleshooterText = new QTextEdit;
	troubleshooterText->setReadOnly(true);

	scrollArea = new QScrollArea;
	scrollArea->setWidget(troubleshooterText);
	scrollArea->setWidgetResizable(true);
	scrollArea->setLineWidth(0);
	scrollArea->setFrameShape(QFrame::NoFrame);
	settingsPages->addWidget(scrollArea);

	// Help page
	auto helpPage = new QWidget;
	auto helpPageLayout = new QVBoxLayout;
	helpPage->setLayout(helpPageLayout);
	scrollArea = new QScrollArea;
	scrollArea->setWidget(helpPage);
	scrollArea->setWidgetResizable(true);
	scrollArea->setLineWidth(0);
	scrollArea->setFrameShape(QFrame::NoFrame);

	auto helpInfoBox = new QGroupBox(QString::fromUtf8(obs_module_text("HelpTitle")));
	helpInfoBox->setStyleSheet("padding-top: 12px");
	auto helpLayout = new QVBoxLayout;
	helpInfoBox->setLayout(helpLayout);

	auto helpLabel = new QLabel(QString::fromUtf8(obs_module_text("HelpText")));
	helpLabel->setStyleSheet("font-size: 14px");
	helpLabel->setWordWrap(true);
	helpLabel->setTextFormat(Qt::RichText);
	helpLabel->setOpenExternalLinks(true);
	helpLayout->addWidget(helpLabel, 1);
	helpPageLayout->addWidget(helpInfoBox, 1, Qt::AlignTop);

	settingsPages->addWidget(scrollArea);

	//canvasPage

	canvasLayout = new QFormLayout;
	canvasLayout->setContentsMargins(9, 2, 9, 9);
	canvasLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
	canvasLayout->setLabelAlignment(Qt::AlignRight | Qt::AlignTrailing | Qt::AlignVCenter);

	auto canvas_title_layout = new QHBoxLayout;
	auto canvas_title = new QLabel(QString::fromUtf8(obs_module_text("Canvas")));
	canvas_title->setStyleSheet(QString::fromUtf8("font-weight: bold;"));
	canvas_title_layout->addWidget(canvas_title, 0, Qt::AlignLeft);
	//auto guide_link = new QLabel(QString::fromUtf8("<a href=\"https://l.aitum.tv/vh-streaming-settings\">") + QString::fromUtf8(obs_module_text("ViewGuide")) + QString::fromUtf8("</a>"));
	//guide_link->setOpenExternalLinks(true);

	auto addButton = new QPushButton(QIcon(":/res/images/plus.svg"), QString::fromUtf8(obs_module_text("AddCanvas")));
	addButton->setProperty("themeID", QVariant(QString::fromUtf8("addIconSmall")));
	addButton->setProperty("class", "icon-plus");

	connect(addButton, &QPushButton::clicked, [this] { AddCanvas(); });

	//streaming_title_layout->addWidget(guide_link, 0, Qt::AlignRight);
	canvas_title_layout->addWidget(addButton, 0, Qt::AlignRight);

	canvasLayout->addRow(canvas_title_layout);

	auto mainCanvasGroup = new QGroupBox;
	mainCanvasGroup->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
	mainCanvasGroup->setStyleSheet(QString("QGroupBox{background-color: %1; padding-top: 4px;}")
					       .arg(palette().color(QPalette::ColorRole::Mid).name(QColor::HexRgb)));

	auto mainCanvasGroupLayout = new QFormLayout;
	mainCanvasGroupLayout->setContentsMargins(9, 2, 9, 9);
	mainCanvasGroupLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
	mainCanvasGroupLayout->setLabelAlignment(Qt::AlignRight | Qt::AlignTrailing | Qt::AlignVCenter);

	auto mainTitle = new QLabel(QString::fromUtf8(obs_module_text("SettingsMainCanvasTitle")));
	mainTitle->setStyleSheet("font-weight: bold;");
	mainCanvasGroupLayout->addRow(mainTitle);

	auto mainDescription = new QLabel(QString::fromUtf8(obs_module_text("SettingsMainCanvasDescription")));
	//	mainTitle->setStyleSheet(QString::fromUtf8("font-weight: bold;"));
	mainCanvasGroupLayout->addRow(mainDescription);

	mainCanvasGroup->setLayout(mainCanvasGroupLayout);

	canvasLayout->addRow(mainCanvasGroup);

	canvasPage->setLayout(canvasLayout);

	outputsLayout = new QFormLayout;
	outputsLayout->setContentsMargins(9, 2, 9, 9);
	outputsLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
	outputsLayout->setLabelAlignment(Qt::AlignRight | Qt::AlignTrailing | Qt::AlignVCenter);

	auto output_title_layout = new QHBoxLayout;
	auto output_title = new QLabel(QString::fromUtf8(obs_module_text("Outputs")));
	output_title->setStyleSheet(QString::fromUtf8("font-weight: bold;"));
	output_title_layout->addWidget(output_title, 0, Qt::AlignLeft);
	//auto guide_link = new QLabel(QString::fromUtf8("<a href=\"https://l.aitum.tv/vh-streaming-settings\">") + QString::fromUtf8(obs_module_text("ViewGuide")) + QString::fromUtf8("</a>"));
	//guide_link->setOpenExternalLinks(true);
	//	addButton = new QPushButton(QIcon(":/res/images/plus.svg"), QString::fromUtf8(obs_module_text("AddOutput")));
	//	addButton->setProperty("themeID", QVariant(QString::fromUtf8("addIconSmall")));
	// 	addButton->setProperty("class", "icon-plus");
	//	connect(addButton, &QPushButton::clicked, [this] {
	//		if (!vertical_outputs)
	//			return;
	//		auto s = obs_data_create();
	//		obs_data_set_string(s, "name", obs_module_text("Unnamed"));
	//		obs_data_array_push_back(vertical_outputs, s);
	//		AddServer(outputsLayout, s);
	//		obs_data_release(s);
	//	});

	auto outputAddButton = new QPushButton(QIcon(":/res/images/plus.svg"), QString::fromUtf8(obs_module_text("AddOutput")));
	outputAddButton->setProperty("themeID", QVariant(QString::fromUtf8("addIconSmall")));
	outputAddButton->setProperty("class", "icon-plus");
	connect(outputAddButton, &QPushButton::clicked, [this] {
		QMenu addMenu;

		auto a =
			addMenu.addAction(QIcon(":/aitum/media/stream.svg"), QString::fromUtf8(obs_module_text("AddStreamOutput")));
		connect(a, &QAction::triggered, [this] { AddStream(); });

		a = addMenu.addAction(QIcon(":/aitum/media/record.svg"), QString::fromUtf8(obs_module_text("AddRecordOutput")));
		connect(a, &QAction::triggered, [this] { AddRecord(false); });
		//a->setEnabled(false);
		a = addMenu.addAction(QIcon(":/aitum/media/backtrack_off.svg"),
				      QString::fromUtf8(obs_module_text("AddBacktrackOutput")));
		connect(a, &QAction::triggered, [this] { AddRecord(true); });
		a = addMenu.addAction(QIcon(":/aitum/media/virtual_cam_off.svg"),
				      QString::fromUtf8(obs_module_text("AddVirtualCameraOutput")));
		connect(a, &QAction::triggered, [this] { AddVirtualCam(); });
		a = addMenu.addAction(QIcon(":/aitum/media/ffmpeg_off.svg"), QString::fromUtf8(obs_module_text("AddFfmpegOutput")));
		connect(a, &QAction::triggered, [this] { AddFfmpeg(); });
		addMenu.exec(QCursor::pos());
	});

	output_title_layout->addWidget(outputAddButton, 0, Qt::AlignRight);

	outputsLayout->addRow(output_title_layout);

	auto outputGroup = new QGroupBox;
	outputGroup->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
	outputGroup->setStyleSheet(QString("QGroupBox{background-color: %1; padding-top: 4px;}")
					   .arg(palette().color(QPalette::ColorRole::Mid).name(QColor::HexRgb)));

	auto outputLayout = new QFormLayout;
	outputLayout->setContentsMargins(9, 2, 9, 9);
	outputLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
	outputLayout->setLabelAlignment(Qt::AlignRight | Qt::AlignTrailing | Qt::AlignVCenter);

	auto mainTitle2 = new QLabel(QString::fromUtf8(obs_module_text("SettingsMainOutputTitle")));
	mainTitle2->setStyleSheet("font-weight: bold;");
	outputLayout->addRow(mainTitle2);

	auto mainDescription2 = new QLabel(QString::fromUtf8(obs_module_text("SettingsMainOutputDescription")));

	//	mainTitle->setStyleSheet(QString::fromUtf8("font-weight: bold;"));
	outputLayout->addRow(mainDescription2);

	auto mainOutputLayout = new QHBoxLayout;
	mainStream = new QCheckBox(QString::fromUtf8(obs_module_text("Stream")));
	mainStream->setIcon(QIcon(":/aitum/media/stream.svg"));
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
	connect(mainStream, &QCheckBox::checkStateChanged, [this] {
#else
	connect(mainStream, &QCheckBox::stateChanged, [this] {
#endif
		obs_data_set_bool(main_settings, "main_stream_output_show", mainStream->isChecked());
	});
	mainOutputLayout->addWidget(mainStream);
	mainRecord = new QCheckBox(QString::fromUtf8(obs_module_text("Record")));
	mainRecord->setIcon(QIcon(":/aitum/media/record.svg"));
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
	connect(mainRecord, &QCheckBox::checkStateChanged, [this] {
#else
	connect(mainRecord, &QCheckBox::stateChanged, [this] {
#endif
		obs_data_set_bool(main_settings, "main_record_output_show", mainRecord->isChecked());
	});
	mainOutputLayout->addWidget(mainRecord);
	mainBacktrack = new QCheckBox(QString::fromUtf8(obs_module_text("Backtrack")));
	mainBacktrack->setIcon(QIcon(":/aitum/media/backtrack_off.svg"));
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
	connect(mainBacktrack, &QCheckBox::checkStateChanged, [this] {
#else
	connect(mainBacktrack, &QCheckBox::stateChanged, [this] {
#endif
		obs_data_set_bool(main_settings, "main_backtrack_output_show", mainBacktrack->isChecked());
	});
	mainOutputLayout->addWidget(mainBacktrack);
	mainVirtualCam = new QCheckBox(QString::fromUtf8(obs_module_text("VirtualCamera")));
	mainVirtualCam->setIcon(QIcon(":/aitum/media/virtual_cam_off.svg"));
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
	connect(mainVirtualCam, &QCheckBox::checkStateChanged, [this] {
#else
	connect(mainVirtualCam, &QCheckBox::stateChanged, [this] {
#endif
		obs_data_set_bool(main_settings, "main_virtual_cam_output_show", mainVirtualCam->isChecked());
	});
	mainOutputLayout->addWidget(mainVirtualCam);
	outputLayout->addRow(QString::fromUtf8(obs_module_text("SettingsMainOutputShow")), mainOutputLayout);

	outputGroup->setLayout(outputLayout);

	outputsLayout->addRow(outputGroup);

	outputsPage->setLayout(outputsLayout);

	// Support page
	QWidget *supportPage = new QWidget;
	auto supportPageLayout = new QVBoxLayout;
	supportPage->setLayout(supportPageLayout);

	auto supportInfoBox = new QGroupBox(QString::fromUtf8(obs_module_text("SupportTitle")));
	supportInfoBox->setStyleSheet("padding-top: 12px");
	auto supportLayout = new QVBoxLayout;
	supportInfoBox->setLayout(supportLayout);

	auto supportLabel = new QLabel(QString::fromUtf8(obs_module_text("SupportText")));
	supportLabel->setStyleSheet("font-size: 14px");
	supportLabel->setWordWrap(true);
	supportLabel->setTextFormat(Qt::RichText);
	supportLabel->setOpenExternalLinks(true);
	supportLayout->addWidget(supportLabel, 1);
	supportPageLayout->addWidget(supportInfoBox, 1, Qt::AlignTop);

	settingsPages->addWidget(supportPage);

	///
	const auto version =
		new QLabel(QString::fromUtf8(obs_module_text("Version")) + " " + QString::fromUtf8(PROJECT_VERSION) + " " +
			   QString::fromUtf8(obs_module_text("MadeBy")) + " <a href=\"https://aitum.tv\">Aitum</a>");
	version->setOpenExternalLinks(true);
	version->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);

	newVersion = new QLabel;
	newVersion->setProperty("themeID", "warning");
	newVersion->setProperty("class", "text-warning");
	newVersion->setVisible(false);
	newVersion->setOpenExternalLinks(true);
	newVersion->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);

	auto buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);

	connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

	QHBoxLayout *bottomLayout = new QHBoxLayout;
	bottomLayout->addWidget(version, 1, Qt::AlignLeft);
	bottomLayout->addWidget(newVersion, 1, Qt::AlignLeft);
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
	connect(generalCanvasButton, &QPushButton::clicked, [this] { listWidget->setCurrentRow(1); });

	connect(generalOutputsButton, &QPushButton::clicked, [this] { listWidget->setCurrentRow(2); });

	connect(generalHelpButton, &QPushButton::clicked, [this] { listWidget->setCurrentRow(listWidget->count() - 2); });

	connect(generalSupportAitumButton, &QPushButton::clicked, [this] { listWidget->setCurrentRow(listWidget->count() - 1); });
}

OBSBasicSettings::~OBSBasicSettings()
{
	if (extra_outputs) {
		obs_data_array_release(extra_outputs);
	}
	for (auto it = video_encoder_properties.begin(); it != video_encoder_properties.end(); it++) {
		obs_properties_destroy(it->second);
	}
	for (auto it = audio_encoder_properties.begin(); it != audio_encoder_properties.end(); it++) {
		obs_properties_destroy(it->second);
	}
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
	return listWidget->item(2)->icon();
}

QIcon OBSBasicSettings::GetOutputIcon() const
{
	return listWidget->item(1)->icon();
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

QIcon OBSBasicSettings::GetHelpIcon() const
{
	return listWidget->item(4)->icon();
}

QIcon OBSBasicSettings::GetCanvasIcon() const
{
	return listWidget->item(1)->icon();
}

QIcon OBSBasicSettings::GetAitumIcon() const
{
	return listWidget->item(5)->icon();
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
	//listWidget->item(1)->setIcon(icon);
	listWidget->item(2)->setIcon(icon);
	generalOutputsButton->setIcon(icon);
}

void OBSBasicSettings::SetOutputIcon(const QIcon &icon)
{
	UNUSED_PARAMETER(icon);
	listWidget->item(1)->setIcon(icon);
	generalCanvasButton->setIcon(icon);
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

void OBSBasicSettings::SetHelpIcon(const QIcon &icon)
{
	listWidget->item(4)->setIcon(icon);
	generalHelpButton->setIcon(icon);
}

void OBSBasicSettings::SetCanvasIcon(const QIcon &icon)
{
	listWidget->item(1)->setIcon(icon);
	generalCanvasButton->setIcon(icon);
}

void OBSBasicSettings::SetAitumIcon(const QIcon &icon)
{
	listWidget->item(5)->setIcon(icon);
	generalSupportAitumButton->setIcon(icon);
}

void OBSBasicSettings::AddCanvas(QFormLayout *canvasesLayout, obs_data_t *settings, obs_data_array_t *canvas)
{
	auto canvasGroup = new QGroupBox;
	canvasGroup->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
	canvasGroup->setProperty("altColor", QVariant(true));
	canvasGroup->setProperty("customTitle", QVariant(true));
	canvasGroup->setStyleSheet(
		QString("QGroupBox[altColor=\"true\"]{background-color: %1;} QGroupBox[customTitle=\"true\"]{padding-top: 4px;}")
			.arg(palette().color(QPalette::ColorRole::Mid).name(QColor::HexRgb)));

	auto canvasLayout = new QFormLayout;
	canvasLayout->setContentsMargins(9, 2, 9, 2);

	canvasLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
	canvasLayout->setLabelAlignment(Qt::AlignRight | Qt::AlignTrailing | Qt::AlignVCenter);

	// Title
	auto canvas_title_layout = new QHBoxLayout;

	//auto platformIconLabel = new QLabel;
	//auto platformIcon = ConfigUtils::getPlatformIconFromEndpoint(QString::fromUtf8(obs_data_get_string(settings, "stream_server")));
	//platformIconLabel->setPixmap(platformIcon.pixmap(36, 36));
	//canvas_title_layout->addWidget(platformIconLabel, 0);

	//auto canvas_title = new QLabel(QString::fromUtf8(obs_data_get_string(settings, "name")));
	auto canvas_title = new QToolButton;
	canvas_title->setText(QString::fromUtf8(obs_data_get_string(settings, "name")));
	canvas_title->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	canvas_title->setArrowType(Qt::ArrowType::RightArrow);
	canvas_title->setCheckable(true);
	canvas_title->setChecked(false);
	canvas_title->setStyleSheet(QString("QToolButton{background-color: %1;font-weight: bold;border: none;}")
					    .arg(palette().color(QPalette::ColorRole::Mid).name(QColor::HexRgb)));
	canvas_title_layout->addWidget(canvas_title, 1, Qt::AlignLeft);

	auto canvas_color = new QPushButton(QString::fromUtf8("Color"));
	auto c = color_from_int(obs_data_get_int(settings, "color"));
	canvas_color->setStyleSheet(QString("border: 2px solid %1;").arg(c.name(QColor::HexRgb)));
	canvas_title_layout->addWidget(canvas_color, 0, Qt::AlignCenter);
	connect(canvas_color, &QPushButton::clicked, [this, canvas_color, settings] {
		auto currentColor = color_from_int(obs_data_get_int(settings, "color"));
		QColor newColor = QColorDialog::getColor(currentColor, this, QString::fromUtf8(obs_module_text("SelectColor")));
		if (newColor.isValid()) {
			obs_data_set_int(settings, "color", color_to_int(newColor));
			canvas_color->setStyleSheet(QString("border: 2px solid %1;").arg(newColor.name(QColor::HexRgb)));
		}
	});

	const bool expanded = obs_data_get_bool(settings, "expanded");
	auto advancedGroup = new QFrame;
	advancedGroup->setContentsMargins(0, 4, 0, 0);

	if (expanded) {
		canvas_title->setArrowType(Qt::ArrowType::DownArrow);
	} else {
		advancedGroup->setVisible(false);
	}

	connect(canvas_title, &QToolButton::toggled, [advancedGroup, canvas_title, settings](bool checked) {
		advancedGroup->setVisible(checked);
		obs_data_set_bool(settings, "expanded", checked);
		canvas_title->setArrowType(checked ? Qt::ArrowType::DownArrow : Qt::ArrowType::RightArrow);
	});

	auto advancedGroupLayout = new QFormLayout;
	advancedGroup->setLayout(advancedGroupLayout);

	auto nameEdit = new QLineEdit(QString::fromUtf8(obs_data_get_string(settings, "name")));
	advancedGroupLayout->addRow(QString::fromUtf8(obs_module_text("CanvasName")), nameEdit);
	connect(nameEdit, &QLineEdit::textChanged, [this, nameEdit, settings, canvas, canvas_title] {
		auto newName = nameEdit->text().trimmed();
		if (newName.isEmpty()) {
			newName = QString::fromUtf8(obs_module_text("Unnamed"));
			nameEdit->setText(newName);
		}
		obs_data_set_string(settings, "name", newName.toUtf8().constData());
		canvas_title->setText(newName);
	});

	auto colorFormat = new QComboBox;
	colorFormat->addItem(QString::fromUtf8(obs_module_text("CanvasColorFormatMain")), "");
	colorFormat->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorFormat.NV12")),
			     "NV12");
	colorFormat->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorFormat.I420")),
			     "I420");
	colorFormat->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorFormat.I444")),
			     "I444");
	colorFormat->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorFormat.P010")),
			     "P010");
	colorFormat->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorFormat.I010")),
			     "I010");
	colorFormat->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorFormat.P216")),
			     "P216");
	colorFormat->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorFormat.P416")),
			     "P416");
	colorFormat->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorFormat.BGRA")),
			     "BGRA");
	auto cf = QString::fromUtf8(obs_data_get_string(settings, "color_format"));
	for (auto i = 0; i < colorFormat->count(); i++) {
		if (colorFormat->itemData(i).toString() == cf) {
			colorFormat->setCurrentIndex(i);
			break;
		}
	}
	if (colorFormat->currentIndex() == -1) {
		colorFormat->setCurrentIndex(0);
	}

	connect(colorFormat, &QComboBox::currentIndexChanged, [this, colorFormat, settings] {
		auto text = colorFormat->currentData().toString();
		obs_data_set_string(settings, "color_format", text.toUtf8().constData());
	});

	auto drawSafeAreas =
		new QCheckBox(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.General.Multiview.DrawSafeAreas")));
	drawSafeAreas->setChecked(obs_data_get_bool(settings, "draw_safe_areas"));
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
	connect(drawSafeAreas, &QCheckBox::checkStateChanged,
#else
	connect(drawSafeAreas, &QCheckBox::stateChanged,
#endif
		[drawSafeAreas, settings] { obs_data_set_bool(settings, "draw_safe_areas", drawSafeAreas->isChecked()); });

	auto resolution = new QComboBox;
	resolution->setEditable(true);
	resolution->addItem("720x1280");
	resolution->addItem("1080x1920");
	resolution->addItem("1080x1350");
	resolution->addItem("1280x720");
	resolution->addItem("1920x1080");
	resolution->addItem("2560x1440");
	resolution->addItem("3840x2160");
	auto canvas_width = obs_data_get_int(settings, "width");
	if (canvas_width < 1) {
		canvas_width = 1080;
	}
	auto canvas_height = obs_data_get_int(settings, "height");
	if (canvas_height < 1) {
		canvas_height = 1920;
	}
	resolution->setCurrentText(QString::number(canvas_width) + "x" + QString::number(canvas_height));

	connect(resolution, &QComboBox::editTextChanged, [this, resolution, settings] {
		auto text = resolution->currentText().trimmed();
		auto parts = text.split('x');
		if (parts.size() != 2) {
			return;
		}
		bool ok1 = false;
		bool ok2 = false;
		auto width = parts[0].toInt(&ok1);
		auto height = parts[1].toInt(&ok2);
		if (!ok1 || !ok2 || width < 1 || height < 1) {
			return;
		}
		obs_data_set_int(settings, "width", width);
		obs_data_set_int(settings, "height", height);
	});

	auto cloneCombo = new QComboBox;
	obs_enum_canvases(
		[](void *param, obs_canvas_t *canvas) {
			auto combo = (QComboBox *)param;
			auto name = QString::fromUtf8(obs_canvas_get_name(canvas));
			if (name == "Components") {
				return true;
			}
			combo->addItem(name);
			return true;
		},
		cloneCombo);
	cloneCombo->setCurrentText(QString::fromUtf8(obs_data_get_string(settings, "clone")));
	connect(cloneCombo, &QComboBox::currentTextChanged, [this, cloneCombo, settings] {
		auto text = cloneCombo->currentText().trimmed();
		obs_data_set_string(settings, "clone", text.toUtf8().constData());
	});

	auto replaceLayout = new QGridLayout;
	auto replaceLabel = new QLabel(QString::fromUtf8(obs_module_text("CanvasCloneReplace")));
	replaceLayout->addWidget(replaceLabel, 0, 0);
	auto replacementLabel = new QLabel(QString::fromUtf8(obs_module_text("CanvasCloneReplacement")));
	replaceLayout->addWidget(replacementLabel, 0, 1);
	auto replace_sources = obs_data_get_array(settings, "replace_sources");
	if (!replace_sources) {
		replace_sources = obs_data_array_create();
		obs_data_set_array(settings, "replace_sources", replace_sources);
	}
	for (int i = 0; i < 5; i++) {
		obs_data_t *item = obs_data_array_item(replace_sources, i);
		if (!item) {
			item = obs_data_create();
			obs_data_array_push_back(replace_sources, item);
		}
		auto sourceCombo = new QComboBox;
		sourceCombo->setEditable(true);
		sourceCombo->insertItem(0, "");
		connect(sourceCombo, &QComboBox::editTextChanged, [this, sourceCombo, item] {
			auto text = sourceCombo->currentText().trimmed();
			obs_data_set_string(item, "source", text.toUtf8().constData());
		});
		sourceCombos.push_back(std::make_pair(sourceCombo, QString::fromUtf8(obs_data_get_string(item, "source"))));

		auto replaceCombo = new QComboBox;
		replaceCombo->setEditable(true);
		replaceCombo->insertItem(0, "");
		connect(replaceCombo, &QComboBox::editTextChanged, [this, replaceCombo, item] {
			auto text = replaceCombo->currentText().trimmed();
			obs_data_set_string(item, "replacement", text.toUtf8().constData());
		});
		sourceCombos.push_back(std::make_pair(replaceCombo, QString::fromUtf8(obs_data_get_string(item, "replacement"))));
		replaceLayout->addWidget(sourceCombo, i + 1, 0);
		replaceLayout->addWidget(replaceCombo, i + 1, 1);

		obs_data_release(item);
	}
	obs_data_array_release(replace_sources);

	bool clone = strcmp(obs_data_get_string(settings, "type"), "clone") == 0;

	auto canvas_type = new QComboBox;
	canvas_type->addItem(QString::fromUtf8(obs_module_text("ExtraCanvas")), "extra");
	canvas_type->addItem(QString::fromUtf8(obs_module_text("CanvasClone")), "clone");
	if (clone) {
		canvas_type->setCurrentIndex(1);
	} else {
		canvas_type->setCurrentIndex(0);
	}
	advancedGroupLayout->addRow(QString::fromUtf8(obs_module_text("CanvasType")), canvas_type);
	connect(canvas_type, &QComboBox::currentIndexChanged,
		[this, canvas_type, settings, advancedGroupLayout, resolution, cloneCombo, replaceLayout] {
			auto text = canvas_type->currentData().toString();
			obs_data_set_string(settings, "type", text.toUtf8().constData());
			bool clone = text == "clone";
			advancedGroupLayout->setRowVisible(resolution, !clone);
			advancedGroupLayout->setRowVisible(cloneCombo, clone);
			advancedGroupLayout->setRowVisible(replaceLayout, clone);
		});

	advancedGroupLayout->addRow(QString::fromUtf8(obs_module_text("CanvasResolution")), resolution);
	advancedGroupLayout->setRowVisible(resolution, !clone);
	advancedGroupLayout->addRow(QString::fromUtf8(obs_module_text("CanvasClone")), cloneCombo);
	advancedGroupLayout->setRowVisible(cloneCombo, clone);
	advancedGroupLayout->addRow(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorFormat")),
				    colorFormat);
	advancedGroupLayout->addWidget(drawSafeAreas);
	advancedGroupLayout->addRow(replaceLayout);
	advancedGroupLayout->setRowVisible(replaceLayout, clone);

	// Remove button
	auto removeButton =
		new QPushButton(QIcon(":/res/images/minus.svg"), QString::fromUtf8(obs_frontend_get_locale_string("Remove")));
	removeButton->setProperty("themeID", QVariant(QString::fromUtf8("removeIconSmall")));
	removeButton->setProperty("class", "icon-minus");
	connect(removeButton, &QPushButton::clicked, [this, canvasLayout, canvasGroup, settings, canvas, canvas_title] {
		QMessageBox mb(QMessageBox::Question, QString::fromUtf8(obs_frontend_get_locale_string("ConfirmRemove.Title")),
			       QString::fromUtf8(obs_frontend_get_locale_string("ConfirmRemove.Text")).arg(canvas_title->text()),
			       QMessageBox::StandardButtons(QMessageBox::Yes | QMessageBox::No));
		mb.setDefaultButton(QMessageBox::NoButton);
		if (mb.exec() != QMessageBox::Yes) {
			return;
		}

		canvasLayout->removeWidget(canvasGroup);
		RemoveWidget(canvasGroup);
		obs_data_set_bool(settings, "delete", true);
	});
	canvas_title_layout->addWidget(removeButton, 0, Qt::AlignRight);

	canvasLayout->addRow(canvas_title_layout);

	canvasLayout->addRow(advancedGroup);

	canvasGroup->setLayout(canvasLayout);

	canvasesLayout->addRow(canvasGroup);
}

void OBSBasicSettings::AddUnmanagedCanvas(std::string name)
{
	auto canvasGroup = new QGroupBox();
	canvasGroup->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
	canvasGroup->setProperty("altColor", QVariant(true));
	canvasGroup->setProperty("customTitle", QVariant(true));
	canvasGroup->setStyleSheet(
		QString("QGroupBox[altColor=\"true\"]{background-color: %1;} QGroupBox[customTitle=\"true\"]{padding-top: 4px;}")
			.arg(palette().color(QPalette::ColorRole::Mid).name(QColor::HexRgb)));

	// Title
	auto canvas_title_layout = new QHBoxLayout;

	canvas_title_layout->addWidget(new QLabel(QString::fromStdString(name)), 1, Qt::AlignLeft);

	canvas_title_layout->addWidget(new QLabel(QString::fromUtf8(obs_module_text("UnmanagedCanvas"))), 1, Qt::AlignLeft);

	auto addButton = new QPushButton(QIcon(":/res/images/plus.svg"), QString::fromUtf8(obs_module_text("ManageCanvas")));
	addButton->setProperty("themeID", QVariant(QString::fromUtf8("addIconSmall")));
	addButton->setProperty("class", "icon-plus");

	connect(addButton, &QPushButton::clicked, [this, canvasGroup, name] {
		if (!main_settings) {
			return;
		}
		canvasLayout->removeWidget(canvasGroup);
		RemoveWidget(canvasGroup);

		auto canvases = obs_data_get_array(main_settings, "canvas");
		if (!canvases) {
			canvases = obs_data_array_create();
			obs_data_set_array(main_settings, "canvas", canvases);
		}
		auto s = obs_data_create();
		// Set the info from the output dialog
		obs_data_set_string(s, "name", name.c_str());
		obs_data_set_int(s, "color", 0x1F1A17);
		obs_data_set_bool(s, "expanded", true);

		auto canvas = obs_get_canvas_by_name(name.c_str());
		if (canvas) {
			struct obs_video_info ovi;
			if (obs_canvas_get_video_info(canvas, &ovi)) {
				obs_data_set_int(s, "width", ovi.base_width);
				obs_data_set_int(s, "height", ovi.base_height);
			}
			obs_canvas_release(canvas);
		}
		obs_data_array_push_back(canvases, s);
		AddCanvas(canvasLayout, s, canvases);
		LoadSourceCombos();
		obs_data_release(s);
		obs_data_array_release(canvases);
	});

	canvas_title_layout->addWidget(addButton, 0, Qt::AlignRight);

	canvasGroup->setLayout(canvas_title_layout);

	canvasLayout->addRow(canvasGroup);
}

void OBSBasicSettings::LoadSettings(obs_data_t *settings)
{
	while (canvasLayout->rowCount() > 2) {
		auto i = canvasLayout->takeRow(2).fieldItem;
		RemoveLayoutItem(i);
		canvasLayout->removeRow(2);
	}
	hotkeys.clear();
	main_settings = settings;

	auto cm = -1;
	for (int i = 0; i < modesTabBar->count(); i++) {
		auto d = modesTabBar->tabData(i);
		if (d.isNull() || !d.isValid() || d.toString().isEmpty()) {
			continue;
		}
		std::string ss = "tab_show_";
		ss += d.toString().toUtf8().constData();
		auto ts = obs_data_get_int(settings, ss.c_str());
		if (cm == -1) {
			cm = ts;
		} else if (cm != ts) {
			cm = -1;
			break;
		}
	}
	if (cm == 0) {
		compactTabsCheckBox->setCheckState(Qt::CheckState::Unchecked);
	} else if (cm == 1) {
		compactTabsCheckBox->setCheckState(Qt::CheckState::Checked);
	} else {
		compactTabsCheckBox->setTristate(true);
		compactTabsCheckBox->setCheckState(Qt::CheckState::PartiallyChecked);
	}

	auto canvas = settings ? obs_data_get_array(settings, "canvas") : nullptr;

	obs_data_array_enum(
		canvas,
		[](obs_data_t *data2, void *param) {
			if (obs_data_get_bool(data2, "delete")) {
				return;
			}
			auto d = (OBSBasicSettings *)param;
			if (!d->main_settings) {
				return;
			}
			auto canvas2 = obs_data_get_array(d->main_settings, "canvas");
			//auto c = obs_get_canvas_by_name(obs_data_get_string(data2, "name"));
			d->AddCanvas(d->canvasLayout, data2, canvas2);
			obs_data_array_release(canvas2);
		},
		this);
	obs_data_array_release(canvas);

	std::vector<std::string> not_managed_canvases;
	obs_enum_canvases(
		[](void *param, obs_canvas_t *canvas) {
			if (obs_canvas_removed(canvas)) {
				return true;
			}
			auto canvases = (std::vector<std::string> *)param;
			std::string cn = obs_canvas_get_name(canvas);
			if (cn == "Components") {
				return true;
			}
			auto mc = obs_get_main_canvas();
			if (mc != canvas) {
				canvases->push_back(cn);
			}
			obs_canvas_release(mc);
			return true;
		},
		&not_managed_canvases);

	obs_data_array_enum(
		canvas,
		[](obs_data_t *data2, void *param) {
			if (obs_data_get_bool(data2, "delete")) {
				return;
			}
			auto canvases = (std::vector<std::string> *)param;
			auto it = std::find(canvases->begin(), canvases->end(), obs_data_get_string(data2, "name"));
			if (it != canvases->end()) {
				canvases->erase(it);
			}
		},
		&not_managed_canvases);

	for (const auto &name : not_managed_canvases) {
		AddUnmanagedCanvas(name);
	}

	while (outputsLayout->rowCount() > 2) {
		auto i = outputsLayout->takeRow(2).fieldItem;
		RemoveLayoutItem(i);
		outputsLayout->removeRow(2);
	}
	mainStream->setChecked(settings ? obs_data_get_bool(settings, "main_stream_output_show") : true);
	mainRecord->setChecked(settings ? obs_data_get_bool(settings, "main_record_output_show") : true);
	mainBacktrack->setChecked(settings ? obs_data_get_bool(settings, "main_backtrack_output_show") : true);
	mainVirtualCam->setChecked(settings ? obs_data_get_bool(settings, "main_virtual_cam_output_show") : true);

	obs_data_array_release(extra_outputs);
	extra_outputs = settings ? obs_data_get_array(settings, "outputs") : nullptr;
	if (!extra_outputs && settings) {
		extra_outputs = obs_data_array_create();
		obs_data_set_array(settings, "outputs", extra_outputs);
	}
	obs_data_array_enum(
		extra_outputs,
		[](obs_data_t *data2, void *param) {
			auto d = (OBSBasicSettings *)param;
			if (!d->main_settings) {
				return;
			}
			auto outputs2 = obs_data_get_array(d->main_settings, "outputs");
			d->AddOutput(d->outputsLayout, data2, outputs2);
			obs_data_array_release(outputs2);
		},
		this);

	LoadSourceCombos();
}

void OBSBasicSettings::LoadSourceCombos()
{
	if (sourceCombos.empty()) {
		return;
	}
	for (auto it : sourceCombos) {
		it.first->blockSignals(true);
	}
	obs_enum_all_sources(
		[](void *param, obs_source_t *source) {
			if (obs_obj_is_private(source)) {
				return true;
			}
			auto this_ = (OBSBasicSettings *)param;
			auto name = QString::fromUtf8(obs_source_get_name(source));
			int index = 0;
			auto fc = this_->sourceCombos.front().first;
			while (index < fc->count() && fc->itemText(index).compare(name, Qt::CaseInsensitive) < 0) {
				index++;
			}
			for (auto it : this_->sourceCombos) {
				it.first->insertItem(index, name);
			}

			return true;
		},
		this);
	for (auto it : sourceCombos) {
		it.first->setCurrentText(it.second);
		it.first->blockSignals(false);
	}
	sourceCombos.clear();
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
				if (w) {
					w->setVisible(false);
				}
			}
		}
		encoder_property_widgets.emplace(property, widget);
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
		auto widget = new FocusScrollSpinBox();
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
		encoder_property_widgets.emplace(property, widget);
		connect(widget, &QSpinBox::valueChanged, [this, properties, property, settings, widget, layout] {
			obs_data_set_int(settings, obs_property_name(property), widget->value());
			if (obs_property_modified(property, settings)) {
				RefreshProperties(properties, layout);
			}
		});
	} else if (type == OBS_PROPERTY_FLOAT) {
		auto widget = new FocusScrollDoubleSpinBox();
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
		encoder_property_widgets.emplace(property, widget);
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
			encoder_property_widgets.emplace(property, widget);
			connect(widget, &QPlainTextEdit::textChanged, [this, properties, property, settings, widget, layout] {
				obs_data_set_string(settings, obs_property_name(property), widget->toPlainText().toUtf8());
				if (obs_property_modified(property, settings)) {
					RefreshProperties(properties, layout);
				}
			});
		} else {
			auto widget = new QLineEdit();
			widget->setText(QString::fromUtf8(obs_data_get_string(settings, obs_property_name(property))));
			if (text_type == OBS_TEXT_PASSWORD) {
				widget->setEchoMode(QLineEdit::Password);
			}
			auto label = new QLabel(QString::fromUtf8(obs_property_description(property)));
			layout->addRow(label, widget);
			if (!obs_property_visible(property)) {
				widget->setVisible(false);
				label->setVisible(false);
			}
			encoder_property_widgets.emplace(property, widget);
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

		if (list_type == OBS_COMBO_TYPE_EDITABLE) {
			widget->setEditable(true);
		}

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
			if (idx != -1) {
				widget->setCurrentIndex(idx);
			}
		}

		auto label = new QLabel(QString::fromUtf8(obs_property_description(property)));
		layout->addRow(label, widget);
		if (!obs_property_visible(property)) {
			widget->setVisible(false);
			label->setVisible(false);
		}
		encoder_property_widgets.emplace(property, widget);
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
		auto widget = encoder_property_widgets.at(property);
		auto visible = obs_property_visible(property);
		if (widget->isVisible() != visible) {
			widget->setVisible(visible);
			int row = 0;
			layout->getWidgetPosition(widget, &row, nullptr);
			auto item = layout->itemAt(row, QFormLayout::LabelRole);
			if (item) {
				widget = item->widget();
				if (widget) {
					widget->setVisible(visible);
				}
			}
		}
		obs_property_next(&property);
	}
}

void OBSBasicSettings::SetNewerVersion(QString newer_version_available)
{
	if (newer_version_available.isEmpty()) {
		return;
	}
	newVersion->setText(QString::fromUtf8(obs_module_text("NewVersion")).arg(newer_version_available));
	newVersion->setVisible(true);
}

void OBSBasicSettings::AddCanvas()
{
	QString newName = QString::fromUtf8(obs_module_text("AitumStreamSuiteCanvas"));
	QStringList otherNames;
	auto canvases = obs_data_get_array(main_settings, "canvas");
	obs_data_array_enum(
		canvases,
		[](obs_data_t *data2, void *param) {
			((QStringList *)param)->append(QString::fromUtf8(obs_data_get_string(data2, "name")));
		},
		&otherNames);
	otherNames.removeDuplicates();
	int i = 2;
	while (otherNames.contains(newName)) {
		newName = QString::fromUtf8(obs_module_text("AitumStreamSuiteCanvas")) + " " + QString::number(i++);
	}

	if (!canvases) {
		canvases = obs_data_array_create();
		obs_data_set_array(main_settings, "canvas", canvases);
	}

	auto s = obs_data_create();
	// Set the info from the output dialog
	obs_data_set_string(s, "name", newName.toUtf8().constData());
	obs_data_set_int(s, "color", 0x1F1A17);
	obs_data_set_bool(s, "expanded", true);
	obs_data_array_push_back(canvases, s);
	AddCanvas(canvasLayout, s, canvases);
	LoadSourceCombos();
	obs_data_release(s);

	obs_data_array_release(canvases);
	listWidget->setCurrentRow(1);
}

void OBSBasicSettings::ShowTab(int i)
{
	listWidget->setCurrentRow(i);
}

void OBSBasicSettings::SetCreateType(const char *create_type)
{
	if (!create_type) {
		return;
	}
	if (strcmp(create_type, "stream") == 0) {
		AddStream();
	} else if (strcmp(create_type, "record") == 0) {
		AddRecord(false);
	} else if (strcmp(create_type, "backtrack") == 0) {
		AddRecord(true);
	} else if (strcmp(create_type, "virtual_cam") == 0) {
		AddVirtualCam();
	} else if (strcmp(create_type, "ffmpeg") == 0) {
		AddFfmpeg();
	}
}

QIcon getPlatformIconFromEndpoint(QString endpoint);

void OBSBasicSettings::AddOutput(QFormLayout *outputsLayout, obs_data_t *settings, obs_data_array_t *outputs, bool isNew)
{
	auto outputGroup = new QGroupBox;
	outputGroup->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
	outputGroup->setProperty("altColor", QVariant(true));
	outputGroup->setProperty("customTitle", QVariant(true));
	outputGroup->setStyleSheet(
		QString("QGroupBox[altColor=\"true\"]{background-color: %1;} QGroupBox[customTitle=\"true\"]{padding-top: 4px;}")
			.arg(palette().color(QPalette::ColorRole::Mid).name(QColor::HexRgb)));

	auto outputLayout = new QFormLayout;
	outputLayout->setContentsMargins(9, 2, 9, 2);

	outputLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
	outputLayout->setLabelAlignment(Qt::AlignRight | Qt::AlignTrailing | Qt::AlignVCenter);

	// Title
	auto output_title_layout = new QHBoxLayout;

	auto iconLabel = new QLabel;
	auto output_type = obs_data_get_string(settings, "type");
	if (strcmp(output_type, "record") == 0) {
		iconLabel->setPixmap(QIcon(":/aitum/media/record.svg").pixmap(36, 36));
	} else if (strcmp(output_type, "backtrack") == 0) {
		iconLabel->setPixmap(QIcon(":/aitum/media/backtrack_off.svg").pixmap(36, 36));
	} else if (strcmp(output_type, "virtual_cam") == 0) {
		iconLabel->setPixmap(QIcon(":/aitum/media/virtual_cam_off.svg").pixmap(36, 36));
	} else if (strcmp(output_type, "ffmpeg") == 0) {
		iconLabel->setPixmap(QIcon(":/aitum/media/ffmpeg_off.svg").pixmap(36, 36));
	} else {
		auto platformIcon = getPlatformIconFromEndpoint(QString::fromUtf8(obs_data_get_string(settings, "stream_server")));
		iconLabel->setPixmap(platformIcon.pixmap(36, 36));
	}
	output_title_layout->addWidget(iconLabel, 0);

	const bool expanded = obs_data_get_bool(settings, "expanded");

	auto streaming_title = new QToolButton;
	streaming_title->setText(QString::fromUtf8(obs_data_get_string(settings, "name")));
	streaming_title->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	streaming_title->setArrowType(expanded ? Qt::ArrowType::DownArrow : Qt::ArrowType::RightArrow);
	streaming_title->setCheckable(true);
	streaming_title->setChecked(expanded);
	streaming_title->setStyleSheet(QString::fromUtf8("font-weight: bold;"));

	connect(streaming_title, &QToolButton::toggled,
		[this, streaming_title, settings, outputLayout, outputs, isNew](bool checked) {
			obs_data_set_bool(settings, "expanded", checked);
			streaming_title->setArrowType(checked ? Qt::ArrowType::DownArrow : Qt::ArrowType::RightArrow);
			if (outputLayout->rowCount() == 1 && checked) {
				LoadOutputLayout(settings, outputLayout, outputs, streaming_title, isNew);
				return;
			}
			for (auto i = 1; i < outputLayout->rowCount(); ++i) {
				outputLayout->setRowVisible(i, checked);
			}
		});

	output_title_layout->addWidget(streaming_title, 1, Qt::AlignLeft);

	auto moveUpButton = new QToolButton();
	moveUpButton->setIcon(QIcon(":/res/images/up.svg"));
	moveUpButton->setText(QString::fromUtf8(obs_module_text("MoveUp")));
	moveUpButton->setProperty("themeID", QVariant(QString::fromUtf8("upArrowIconSmall")));
	moveUpButton->setProperty("class", "icon-up");
	connect(moveUpButton, &QPushButton::clicked, [this, outputsLayout, outputGroup, outputs, settings] {
		for (int i = 0; i < outputsLayout->rowCount(); i++) {
			auto item = outputsLayout->itemAt(i, QFormLayout::FieldRole);
			if (item && item->widget() == outputGroup) {
				if (i > 2) {
					auto row = outputsLayout->takeRow(i);
					delete row.labelItem;
					delete row.fieldItem;
					outputsLayout->insertRow(i - 1, outputGroup);
				}
				break;
			}
		}
		auto count = obs_data_array_count(outputs);
		for (size_t i = 0; i < count; i++) {
			auto item = obs_data_array_item(outputs, i);
			if (item == settings) {
				if (i > 0) {
					obs_data_array_erase(outputs, i);
					obs_data_array_insert(outputs, i - 1, settings);
				}
				obs_data_release(item);
				break;
			}
			obs_data_release(item);
		}
	});
	auto moveDownButton = new QToolButton();
	moveDownButton->setIcon(QIcon(":/res/images/down.svg"));
	moveDownButton->setText(QString::fromUtf8(obs_module_text("MoveDown")));
	moveDownButton->setProperty("themeID", QVariant(QString::fromUtf8("downArrowIconSmall")));
	moveDownButton->setProperty("class", "icon-down");

	connect(moveDownButton, &QToolButton::clicked, [this, outputsLayout, outputGroup, outputs, settings] {
		for (int i = 2; i < outputsLayout->rowCount() - 1; i++) {
			auto item = outputsLayout->itemAt(i, QFormLayout::FieldRole);
			if (item && item->widget() == outputGroup) {
				auto row = outputsLayout->takeRow(i);
				delete row.labelItem;
				delete row.fieldItem;
				outputsLayout->insertRow(i + 1, outputGroup);
				break;
			}
		}
		auto count = obs_data_array_count(outputs);
		for (size_t i = 0; i < count - 1; i++) {
			auto item = obs_data_array_item(outputs, i);
			if (item == settings) {
				obs_data_array_erase(outputs, i);
				obs_data_array_insert(outputs, i + 1, settings);
				obs_data_release(item);
				break;
			}
			obs_data_release(item);
		}
	});

	// Remove button
	auto removeButton =
		new QPushButton(QIcon(":/res/images/minus.svg"), QString::fromUtf8(obs_frontend_get_locale_string("Remove")));
	removeButton->setProperty("themeID", QVariant(QString::fromUtf8("removeIconSmall")));
	removeButton->setProperty("class", "icon-minus");
	connect(removeButton, &QPushButton::clicked, [this, outputsLayout, outputGroup, settings, outputs, streaming_title] {
		QMessageBox mb(QMessageBox::Question, QString::fromUtf8(obs_frontend_get_locale_string("ConfirmRemove.Title")),
			       QString::fromUtf8(obs_frontend_get_locale_string("ConfirmRemove.Text")).arg(streaming_title->text()),
			       QMessageBox::StandardButtons(QMessageBox::Yes | QMessageBox::No));
		mb.setDefaultButton(QMessageBox::NoButton);
		if (mb.exec() != QMessageBox::Yes) {
			return;
		}

		for (auto it = hotkeys.begin(); it != hotkeys.end();) {
			auto parent = (*it)->parentWidget();
			if (parent == outputGroup || parent->parentWidget() == outputGroup) {
				it = hotkeys.erase(it);
			} else {
				++it;
			}
		}
		outputsLayout->removeWidget(outputGroup);
		RemoveWidget(outputGroup);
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

		auto output_type = obs_data_get_string(settings, "type");
		if (strcmp(output_type, "record") == 0 || strcmp(output_type, "backtrack") == 0) {
			auto outputDialog = new RecordOutputDialog(this, QString::fromUtf8(obs_data_get_string(settings, "name")),
								   QString::fromUtf8(obs_data_get_string(settings, "path")),
								   QString::fromUtf8(obs_data_get_string(settings, "filename")),
								   QString::fromUtf8(obs_data_get_string(settings, "format")),
								   obs_data_get_int(settings, "max_size_mb"),
								   obs_data_get_int(settings, "max_time_sec"), otherNames,
								   strcmp(output_type, "backtrack") == 0);

			outputDialog->setWindowModality(Qt::WindowModal);
			outputDialog->setModal(true);

			if (outputDialog->exec() == QDialog::Accepted) { // edit an output
				if (!settings) {
					return;
				}

				obs_data_set_bool(settings, "enabled", true);
				// Set the info from the output dialog
				obs_data_set_string(settings, "name", outputDialog->outputName.toUtf8().constData());
				obs_data_set_string(settings, "path", outputDialog->recordPath.toUtf8().constData());
				obs_data_set_string(settings, "filename", outputDialog->filenameFormat.toUtf8().constData());
				obs_data_set_string(settings, "format", outputDialog->fileFormat.toUtf8().constData());
				obs_data_set_int(settings, "max_size_mb", outputDialog->maxSize);
				obs_data_set_int(settings, "max_time_sec", outputDialog->maxTime);

				// Reload
				LoadSettings(main_settings);
			}

			delete outputDialog;

		} else if (strcmp(output_type, "virtual_cam") == 0) {
			std::string name = obs_module_text("VirtualCamera");
			while (true) {
				if (!NameDialog::AskForName(this, QString::fromUtf8(obs_module_text("OutputName")), name)) {
					break;
				}

				if (otherNames.contains(QString::fromUtf8(name))) {
					continue;
				}

				obs_data_set_string(settings, "name", name.c_str());
				LoadSettings(main_settings);
				break;
			}
		} else if (strcmp(output_type, "ffmpeg") == 0) {
			auto outputDialog = new FfmpegOutputDialog(this, otherNames, settings);

			outputDialog->setWindowModality(Qt::WindowModal);
			outputDialog->setModal(true);

			if (outputDialog->exec() == QDialog::Accepted) { // edit an output
				if (!settings) {
					return;
				}

				obs_data_set_bool(settings, "enabled", true);

				outputDialog->SaveSettings(settings);

				// Reload
				LoadSettings(main_settings);
			}

			delete outputDialog;

		} else {
			auto outputDialog =
				new StreamOutputDialog(this, QString::fromUtf8(obs_data_get_string(settings, "name")),
						       QString::fromUtf8(obs_data_get_string(settings, "stream_server")),
						       QString::fromUtf8(obs_data_get_string(settings, "stream_key")), otherNames);

			outputDialog->setWindowModality(Qt::WindowModal);
			outputDialog->setModal(true);

			if (outputDialog->exec() == QDialog::Accepted) { // edit an output
				if (!settings) {
					return;
				}

				obs_data_set_bool(settings, "enabled", true);
				// Set the info from the output dialog
				obs_data_set_string(settings, "name", outputDialog->outputName.toUtf8().constData());
				obs_data_set_string(settings, "stream_server", outputDialog->outputServer.toUtf8().constData());
				obs_data_set_string(settings, "stream_key", outputDialog->outputKey.toUtf8().constData());

				// Reload
				LoadSettings(main_settings);
			}

			delete outputDialog;
		}
	});

	// Buttons to layout
	output_title_layout->addWidget(editButton, 0, Qt::AlignRight);
	output_title_layout->addWidget(removeButton, 0, Qt::AlignRight);
	output_title_layout->addWidget(moveUpButton, 0, Qt::AlignRight);
	output_title_layout->addWidget(moveDownButton, 0, Qt::AlignRight);

	outputLayout->addRow(output_title_layout);

	if (expanded) {
		LoadOutputLayout(settings, outputLayout, outputs, streaming_title, isNew);
	}

	outputGroup->setLayout(outputLayout);

	outputsLayout->addRow(outputGroup);
}

void OBSBasicSettings::LoadOutputLayout(obs_data_t *settings, QFormLayout *outputLayout, obs_data_array_t *outputs,
					QToolButton *streaming_title, bool isNew)
{
	auto canvasCombo = new QComboBox;
	obs_enum_canvases(
		[](void *param, obs_canvas_t *canvas) {
			auto c = (QComboBox *)param;
			auto name = QString::fromUtf8(obs_canvas_get_name(canvas));
			if (name == "Components") {
				return true;
			}
			c->addItem(name);
			return true;
		},
		canvasCombo);
	canvasCombo->setCurrentText(QString::fromUtf8(obs_data_get_string(settings, "canvas")));

	auto canvasLayout = new QVBoxLayout;
	canvasLayout->setContentsMargins(0, 0, 0, 0);
	auto canvasSubLayout = new QHBoxLayout;
	canvasSubLayout->setContentsMargins(0, 0, 0, 0);
	canvasSubLayout->addWidget(canvasCombo);
	QToolButton *add = nullptr;
	auto streamServer = QString::fromUtf8(obs_data_get_string(settings, "stream_server"));
	auto format = obs_data_get_string(settings, "format");
	auto output_type = obs_data_get_string(settings, "type");
	if (((strcmp(output_type, "record") == 0) &&
	     ((strcmp(format, "hybrid_mp4") == 0) || (strcmp(format, "hybrid_mov") == 0) || (strcmp(format, "flv") == 0))) ||
	    ((output_type[0] == '\0' || strcmp(output_type, "stream") == 0) &&
	     (streamServer.startsWith("srt://", Qt::CaseInsensitive) || streamServer.startsWith("rist://", Qt::CaseInsensitive) ||
	      streamServer.contains("whip", Qt::CaseInsensitive)))) {
		add = new QToolButton;
		add->setProperty("themeID", "addIconSmall");
		add->setProperty("class", "icon-plus");
		add->setToolTip(QString::fromUtf8(obs_frontend_get_locale_string("Add")));
		canvasSubLayout->addWidget(add);
	}
	canvasLayout->addLayout(canvasSubLayout);
	outputLayout->addRow(QString::fromUtf8(obs_module_text("Canvas")), canvasLayout);
	//QList<QWidget *> canvasWidgets;

	//outputLayout->insertRow

	QWidget *hotkeyGroup = nullptr;

	if (!isNew) {
		hotkeyGroup = new QWidget;
		outputLayout->addRow(QString::fromUtf8(obs_module_text("Hotkeys")), hotkeyGroup);
		auto hotkeyLayout = new QFormLayout;
		hotkeyLayout->setContentsMargins(0, 0, 0, 0);
		hotkeyGroup->setLayout(hotkeyLayout);
		std::string startName = "AitumStreamSuiteStartOutput";
		startName += obs_data_get_string(settings, "name");
		OBSHotkeyWidget *startHotkeyWidget = nullptr;
		auto hotkey = GetHotkeyByName(startName.c_str());
		if (hotkey) {
			auto id = obs_hotkey_get_id(hotkey);
			std::vector<obs_key_combination_t> combos = GetCombosForHotkey(id);
			auto hn = obs_hotkey_get_name(hotkey);
			startHotkeyWidget = new OBSHotkeyWidget(this, id, hn, combos);
			auto label = new OBSHotkeyLabel;
			label->setText(QString::fromUtf8(obs_module_text("StartHotkey")));
			startHotkeyWidget->label = label;
			hotkeyLayout->addRow(label, startHotkeyWidget);
			hotkeys.push_back(startHotkeyWidget);
		}

		std::string stopName = "AitumStreamSuiteStopOutput";
		stopName += obs_data_get_string(settings, "name");
		hotkey = GetHotkeyByName(stopName.c_str());
		if (hotkey) {
			auto id = obs_hotkey_get_id(hotkey);
			std::vector<obs_key_combination_t> combos = GetCombosForHotkey(id);
			auto hn = obs_hotkey_get_name(hotkey);
			auto stopHotkeyWidget = new OBSHotkeyWidget(this, id, hn, combos);
			auto label = new OBSHotkeyLabel;
			label->setText(QString::fromUtf8(obs_module_text("StopHotkey")));
			stopHotkeyWidget->label = label;
			hotkeyLayout->addRow(label, stopHotkeyWidget);
			hotkeys.push_back(stopHotkeyWidget);
			if (startHotkeyWidget) {
				stopHotkeyWidget->label->pairPartner = startHotkeyWidget->label;
				startHotkeyWidget->label->pairPartner = stopHotkeyWidget->label;
			}
		}

		std::string pauseName = "AitumStreamSuitePause";
		pauseName += obs_data_get_string(settings, "name");
		OBSHotkeyWidget *pauseHotkeyWidget = nullptr;
		hotkey = GetHotkeyByName(pauseName.c_str());
		if (hotkey) {
			auto id = obs_hotkey_get_id(hotkey);
			std::vector<obs_key_combination_t> combos = GetCombosForHotkey(id);
			auto hn = obs_hotkey_get_name(hotkey);
			pauseHotkeyWidget = new OBSHotkeyWidget(this, id, hn, combos);
			auto label = new OBSHotkeyLabel;
			label->setText(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Main.PauseRecording")));
			pauseHotkeyWidget->label = label;
			hotkeyLayout->addRow(label, pauseHotkeyWidget);
			hotkeys.push_back(pauseHotkeyWidget);
		}

		std::string unpauseName = "AitumStreamSuiteUnpause";
		unpauseName += obs_data_get_string(settings, "name");
		hotkey = GetHotkeyByName(unpauseName.c_str());
		if (hotkey) {
			auto id = obs_hotkey_get_id(hotkey);
			std::vector<obs_key_combination_t> combos = GetCombosForHotkey(id);
			auto hn = obs_hotkey_get_name(hotkey);
			auto unpauseHotkeyWidget = new OBSHotkeyWidget(this, id, hn, combos);
			auto label = new OBSHotkeyLabel;
			label->setText(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Main.UnpauseRecording")));
			unpauseHotkeyWidget->label = label;
			hotkeyLayout->addRow(label, unpauseHotkeyWidget);
			hotkeys.push_back(unpauseHotkeyWidget);
			if (pauseHotkeyWidget) {
				unpauseHotkeyWidget->label->pairPartner = pauseHotkeyWidget->label;
				pauseHotkeyWidget->label->pairPartner = unpauseHotkeyWidget->label;
			}
		}

		std::string ebName = "AitumStreamSuiteSaveBacktrack";
		ebName += obs_data_get_string(settings, "name");
		hotkey = GetHotkeyByName(ebName.c_str());
		if (hotkey) {
			auto id = obs_hotkey_get_id(hotkey);
			std::vector<obs_key_combination_t> combos = GetCombosForHotkey(id);
			auto hn = obs_hotkey_get_name(hotkey);
			auto extraHotkeyWidget = new OBSHotkeyWidget(this, id, hn, combos);
			auto label = new OBSHotkeyLabel;
			label->setText(QString::fromUtf8(obs_module_text("SaveBacktrack")));
			extraHotkeyWidget->label = label;
			hotkeyLayout->addRow(label, extraHotkeyWidget);
			hotkeys.push_back(extraHotkeyWidget);
		}

		std::string splitName = "AitumStreamSuiteSplit";
		splitName += obs_data_get_string(settings, "name");
		hotkey = GetHotkeyByName(splitName.c_str());
		if (hotkey) {
			auto id = obs_hotkey_get_id(hotkey);
			std::vector<obs_key_combination_t> combos = GetCombosForHotkey(id);
			auto hn = obs_hotkey_get_name(hotkey);
			auto splitHotkeyWidget = new OBSHotkeyWidget(this, id, hn, combos);
			auto label = new OBSHotkeyLabel;
			label->setText(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Main.SplitFile")));
			splitHotkeyWidget->label = label;
			hotkeyLayout->addRow(label, splitHotkeyWidget);
			hotkeys.push_back(splitHotkeyWidget);
		}

		std::string chapterName = "AitumStreamSuiteChapter";
		chapterName += obs_data_get_string(settings, "name");
		hotkey = GetHotkeyByName(chapterName.c_str());
		if (hotkey) {
			auto id = obs_hotkey_get_id(hotkey);
			std::vector<obs_key_combination_t> combos = GetCombosForHotkey(id);
			auto hn = obs_hotkey_get_name(hotkey);
			auto chapterHotkeyWidget = new OBSHotkeyWidget(this, id, hn, combos);
			auto label = new OBSHotkeyLabel;
			label->setText(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Main.AddChapterMarker")));
			chapterHotkeyWidget->label = label;
			hotkeyLayout->addRow(label, chapterHotkeyWidget);
			hotkeys.push_back(chapterHotkeyWidget);
		}
	}

	if (strcmp(output_type, "virtual_cam") == 0 || strcmp(output_type, "ffmpeg") == 0) {
		connect(canvasCombo, &QComboBox::currentTextChanged, [canvasCombo, settings] {
			obs_data_set_string(settings, "canvas", canvasCombo->currentText().toUtf8().constData());
		});
		return;
	}

	auto advancedGroup = new QGroupBox(QString::fromUtf8(obs_module_text("AdvancedGroupHeader")));
	advancedGroup->setContentsMargins(0, 4, 0, 0);

	advancedGroup->setProperty("customTitle", QVariant(true));
	advancedGroup->setStyleSheet(
		"QGroupBox[customTitle=\"true\"]::title { subcontrol-origin: margin; subcontrol-position: top right; padding: 12px 18px 0 0; }"
		"QGroupBox[customTitle=\"true\"] { padding-top: 4px; padding-bottom: 0;}");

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
	if (add) {
		connect(add, &QToolButton::clicked, [this, advancedTabWidget, settings, outputs, canvasLayout, canvasCombo] {
			auto index = advancedTabWidget->count() - 1;
			if (index >= MAX_OUTPUT_VIDEO_ENCODERS) {
				return;
			}
			auto canvasSubLayout = new QHBoxLayout;
			canvasSubLayout->setContentsMargins(0, 0, 0, 0);
			auto cc = new QComboBox;
			auto video_encoders = obs_data_get_array(settings, "video_encoders");
			if (!video_encoders) {
				video_encoders = obs_data_array_create();
				obs_data_set_array(settings, "video_encoders", video_encoders);
			}
			auto venc_settings = obs_data_array_item(video_encoders, index);
			if (!venc_settings) {
				venc_settings = obs_data_create();
				obs_data_array_insert(video_encoders, index, venc_settings);
			}
			obs_data_array_release(video_encoders);
			AddVideoEncoderPage(advancedTabWidget, venc_settings, outputs, cc, index);
			obs_data_release(venc_settings);

			for (int i = 0; i < canvasCombo->count(); i++) {
				cc->addItem(canvasCombo->itemText(i));
			}
			canvasSubLayout->addWidget(cc);
			auto remove = new QToolButton;
			remove->setProperty("themeID", "removeIconSmall");
			remove->setProperty("class", "icon-minus");
			remove->setToolTip(QString::fromUtf8(obs_frontend_get_locale_string("Remove")));
			canvasSubLayout->addWidget(remove);
			canvasLayout->addLayout(canvasSubLayout);
			connect(remove, &QToolButton::clicked, [this, advancedTabWidget, settings, canvasLayout, canvasSubLayout] {
				auto video_encoders = obs_data_get_array(settings, "video_encoders");
				auto c = canvasLayout->count();
				for (int i = c - 1; i >= 0; i--) {
					auto item = canvasLayout->itemAt(i);
					if (item->layout() == canvasSubLayout) {
						canvasLayout->removeItem(item);
						RemoveLayoutItem(item);
						obs_data_array_erase(video_encoders, i);
						advancedTabWidget->removeTab(i);
					}
				}
				obs_data_array_release(video_encoders);
			});
		});
	}

	auto video_encoders = obs_data_get_array(settings, "video_encoders");
	if (!video_encoders) {
		video_encoders = obs_data_array_create();
		auto venc_settings = obs_data_create();
		obs_data_apply(venc_settings, settings);
		obs_data_array_push_back(video_encoders, venc_settings);
		obs_data_release(venc_settings);
		obs_data_set_array(settings, "video_encoders", video_encoders);
	}
	auto count = obs_data_array_count(video_encoders);
	for (size_t i = 0; i < count; i++) {
		auto venc_settings = obs_data_array_item(video_encoders, i);
		if (i == 0) {
			AddVideoEncoderPage(advancedTabWidget, venc_settings, outputs, canvasCombo, (int)i);
		} else {
			auto canvasSubLayout = new QHBoxLayout;
			canvasSubLayout->setContentsMargins(0, 0, 0, 0);
			auto cc = new QComboBox;
			for (int j = 0; j < canvasCombo->count(); j++) {
				cc->addItem(canvasCombo->itemText(j));
			}
			auto cn = QString::fromUtf8(obs_data_get_string(venc_settings, "canvas"));
			cc->setCurrentText(cn);
			AddVideoEncoderPage(advancedTabWidget, venc_settings, outputs, cc, (int)i);
			canvasSubLayout->addWidget(cc);
			auto remove = new QToolButton;
			remove->setProperty("themeID", "removeIconSmall");
			remove->setProperty("class", "icon-minus");
			remove->setToolTip(QString::fromUtf8(obs_frontend_get_locale_string("Remove")));
			canvasSubLayout->addWidget(remove);
			canvasLayout->addLayout(canvasSubLayout);
			connect(remove, &QToolButton::clicked,
				[this, advancedTabWidget, settings, canvasLayout, canvasSubLayout, i] {
					auto video_encoders = obs_data_get_array(settings, "video_encoders");
					auto c = canvasLayout->count();
					for (int j = c - 1; j >= 0; j--) {
						auto item = canvasLayout->itemAt(j);
						if (item->layout() == canvasSubLayout) {
							canvasLayout->removeItem(item);
							RemoveLayoutItem(item);
							obs_data_array_erase(video_encoders, j);
							advancedTabWidget->removeTab(j);
						}
					}
					obs_data_array_release(video_encoders);
				});
		}
		obs_data_release(venc_settings);
	}
	connect(canvasCombo, &QComboBox::currentTextChanged, [canvasCombo, settings] {
		obs_data_set_string(settings, "canvas", canvasCombo->currentText().toUtf8().constData());
	});

	obs_data_array_release(video_encoders);

	QFrame *customDelayGroup = nullptr;
	QCheckBox *customDelayCheckBox = nullptr;
	bool customDelay = false;
	if (output_type[0] == '\0' || strcmp(output_type, "stream") == 0) {

		customDelay = obs_data_get_bool(settings, "custom_delay");

		customDelayGroup = new QFrame;
		customDelayGroup->setContentsMargins(0, 4, 0, 0);
		customDelayGroup->setVisible(customDelay);

		customDelayCheckBox = new QCheckBox(QString::fromUtf8(obs_module_text("CustomDelay")));
		customDelayCheckBox->setCheckable(true);
		customDelayCheckBox->setChecked(customDelay);
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
		connect(customDelayCheckBox, &QCheckBox::checkStateChanged, [customDelayCheckBox, customDelayGroup, settings] {
#else
		connect(customDelayCheckBox, &QCheckBox::stateChanged, [customDelayCheckBox, customDelayGroup, settings] {
#endif
			const bool is_custom_delay = customDelayCheckBox->isChecked();
			customDelayGroup->setVisible(is_custom_delay);
			obs_data_set_bool(settings, "custom_delay", is_custom_delay);
		});

		auto customDelayLayout = new QFormLayout;
		customDelayGroup->setLayout(customDelayLayout);

		auto streamDelaySec = new FocusScrollSpinBox;
		streamDelaySec->setObjectName("streamDelaySec");
		streamDelaySec->setSuffix(QString::fromUtf8(" s"));
		streamDelaySec->setMinimum(0);
		streamDelaySec->setMaximum(1800);

		streamDelaySec->setValue((int)obs_data_get_int(settings, "delay_sec"));
		connect(streamDelaySec, &QSpinBox::valueChanged,
			[streamDelaySec, settings] { obs_data_set_int(settings, "delay_sec", streamDelaySec->value()); });

		customDelayLayout->addRow(
			QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.StreamDelay.Duration")),
			streamDelaySec);

		auto streamDelayPreserve = new QCheckBox(
			QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.StreamDelay.Preserve")));
		streamDelayPreserve->setChecked(obs_data_get_bool(settings, "delay_preserve"));
		connect(streamDelayPreserve, &QCheckBox::toggled, [streamDelayPreserve, settings] {
			obs_data_set_bool(settings, "delay_preserve", streamDelayPreserve->isChecked());
		});

		customDelayLayout->addRow(QString::fromUtf8(""), streamDelayPreserve);

		outputLayout->addWidget(customDelayCheckBox);
		outputLayout->addRow(customDelayGroup);
	}

	auto audioPage = new QWidget;
	audioPage->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	//	audioPage->setStyleSheet(pageStyle);
	//	audioPage->setProperty("page", true);
	auto audioPageLayout = new QFormLayout;
	audioPage->setLayout(audioPageLayout);

	auto audioEncoder = new QComboBox;
	audioPageLayout->addRow(QString::fromUtf8(obs_module_text("AudioEncoder")), audioEncoder);
	if ((output_type[0] == '\0' || strcmp(output_type, "stream") == 0) &&
	    !streamServer.startsWith("srt://", Qt::CaseInsensitive) && !streamServer.startsWith("rist://", Qt::CaseInsensitive)) {
		QComboBox *vodTrack = nullptr;
		if (config_get_bool(obs_frontend_get_user_config(), "General", "EnableCustomServerVodTrack") ||
		    isTwitchServer(streamServer)) {
			obs_data_set_default_int(settings, "vod_track", -1);
			vodTrack = new QComboBox;
			vodTrack->addItem(QString::fromUtf8(obs_frontend_get_locale_string("None")));
		}

		auto audioTrack = new QComboBox;
		for (int i = 0; i < MAX_AUDIO_MIXES; i++) {
			auto trackConfigName = QString::fromUtf8("Track") + QString::number(i + 1) + QString::fromUtf8("Name");
			auto trackName = QString::fromUtf8(config_get_string(obs_frontend_get_profile_config(), "AdvOut",
									     trackConfigName.toUtf8().constData()));
			if (trackName.isEmpty()) {
				auto trackTranslationName =
					QString::fromUtf8("Basic.Settings.Output.Adv.Audio.Track") + QString::number(i + 1);
				trackName = QString::fromUtf8(
					obs_frontend_get_locale_string(trackTranslationName.toUtf8().constData()));
			}
			if (trackName.isEmpty()) {
				trackName = QString::number(i + 1);
			}
			audioTrack->addItem(trackName);
			if (vodTrack) {
				vodTrack->addItem(trackName);
			}
		}
		audioTrack->setCurrentIndex((int)obs_data_get_int(settings, "audio_track"));
		connect(audioTrack, &QComboBox::currentIndexChanged, [audioTrack, settings] {
			if (audioTrack->currentIndex() >= 0) {
				obs_data_set_int(settings, "audio_track", audioTrack->currentIndex());
			}
		});
		audioPageLayout->addRow(QString::fromUtf8(obs_module_text("AudioTrack")), audioTrack);
		if (vodTrack) {
			vodTrack->setCurrentIndex((int)obs_data_get_int(settings, "vod_track") + 1);
			connect(vodTrack, &QComboBox::currentIndexChanged, [vodTrack, settings] {
				if (vodTrack->currentIndex() >= 0) {
					obs_data_set_int(settings, "vod_track", vodTrack->currentIndex() - 1);
				}
			});
			audioPageLayout->addRow(QString::fromUtf8(obs_module_text("VodTrack")), vodTrack);
		} else {
			obs_data_set_int(settings, "vod_track", -1);
		}
	} else {
		auto at = obs_data_get_int(settings, "audio_tracks");
		std::vector<QCheckBox *> audioTracks;
		auto al = new QHBoxLayout;
		for (size_t i = 0; i < MAX_AUDIO_MIXES; i++) {
			auto trackConfigName = QString::fromUtf8("Track") + QString::number(i + 1) + QString::fromUtf8("Name");
			auto trackName = QString::fromUtf8(config_get_string(obs_frontend_get_profile_config(), "AdvOut",
									     trackConfigName.toUtf8().constData()));
			if (trackName.isEmpty()) {
				auto trackTranslationName =
					QString::fromUtf8("Basic.Settings.Output.Adv.Audio.Track") + QString::number(i + 1);
				trackName = QString::fromUtf8(
					obs_frontend_get_locale_string(trackTranslationName.toUtf8().constData()));
			}
			if (trackName.isEmpty()) {
				trackName = QString::number(i + 1);
			}
			auto check = new QCheckBox(trackName);
			check->setChecked((at & (1ll << i)) != 0);
			audioTracks.push_back(check);
			al->addWidget(check);
		}
		for (size_t i = 0; i < MAX_AUDIO_MIXES; i++) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
			connect(audioTracks[i], &QCheckBox::checkStateChanged, [this, settings, audioTracks] {
#else
			connect(audioTracks[i], &QCheckBox::stateChanged, [this, settings, audioTracks] {
#endif
				long long tracks = 0;
				for (size_t i = 0; i < MAX_AUDIO_MIXES; i++) {
					if (audioTracks[i]->isChecked())
						tracks += (1ll << i);
				}
				if (!tracks)
					tracks = 1;
				obs_data_set_int(settings, "audio_tracks", tracks);
			});
		}
		audioPageLayout->addRow(QString::fromUtf8(obs_module_text("AudioTracks")), al);
	}

	auto audioEncoderGroup = new QWidget();
	audioEncoderGroup->setProperty("altColor", QVariant(true));
	auto audioEncoderGroupLayout = new QFormLayout();
	audioEncoderGroup->setLayout(audioEncoderGroupLayout);
	audioPageLayout->addRow(audioEncoderGroup);

	int audio_encoder_index = 0;
	const char *current_type = obs_data_get_string(settings, "audio_encoder");
	const char *type;
	size_t idx = 0;
	while (obs_enum_encoder_types(idx++, &type)) {
		if (obs_get_encoder_type(type) != OBS_ENCODER_AUDIO) {
			continue;
		}
		uint32_t caps = obs_get_encoder_caps(type);
		if ((caps & (OBS_ENCODER_CAP_DEPRECATED | OBS_ENCODER_CAP_INTERNAL)) != 0) {
			continue;
		}
		if (output_type[0] == '\0' || strcmp(output_type, "stream") == 0) {
			const char *codec = obs_get_encoder_codec(type);
			if (astrcmpi(codec, "aac") != 0 && astrcmpi(codec, "opus") != 0) {
				continue;
			}
		}
		audioEncoder->addItem(QString::fromUtf8(obs_encoder_get_display_name(type)), QVariant(QString::fromUtf8(type)));
		if (strcmp(type, current_type) == 0) {
			audio_encoder_index = audioEncoder->count() - 1;
		}
	}

	connect(audioEncoder, &QComboBox::currentIndexChanged,
		[this, advancedGroup, advancedGroupLayout, audioPageLayout, audioEncoder, audioEncoderGroup,
		 audioEncoderGroupLayout, settings, audioPage] {
			auto encoder_string = audioEncoder->currentData().toString().toUtf8();
			auto encoder = encoder_string.constData();
			const bool encoder_changed = !encoder_string.isEmpty() &&
						     strcmp(obs_data_get_string(settings, "audio_encoder"), encoder) != 0;
			if (encoder_changed) {
				obs_data_set_string(settings, "audio_encoder", encoder);
			}

			auto t = audio_encoder_properties.find(advancedGroup);
			if (t != audio_encoder_properties.end()) {
				obs_properties_destroy(t->second);
				audio_encoder_properties.erase(t);
			}
			for (int i = audioEncoderGroupLayout->rowCount() - 1; i >= 0; i--) {
				audioEncoderGroupLayout->removeRow(i);
			}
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
			audio_encoder_properties[advancedGroup] = stream_encoder_properties;

			obs_property_t *property = obs_properties_first(stream_encoder_properties);
			while (property) {
				AddProperty(stream_encoder_properties, property, aes, audioEncoderGroupLayout);
				obs_property_next(&property);
			}
			obs_data_release(aes);
		});

	if (audio_encoder_index == audioEncoder->currentIndex()) {
		audioEncoder->setCurrentIndex(-1);
	}
	audioEncoder->setCurrentIndex(audio_encoder_index);

	const bool advanced = obs_data_get_bool(settings, "advanced");

	auto advancedButton = new QCheckBox(QString::fromUtf8(obs_module_text("CustomEncoderSettings")));
	advancedButton->setCheckable(true);
	advancedButton->setChecked(advanced);
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
	connect(advancedButton, &QCheckBox::checkStateChanged, [advancedButton, advancedGroup, settings] {
#else
	connect(advancedButton, &QCheckBox::stateChanged, [advancedButton, advancedGroup, settings] {
#endif
		const bool is_advanced = advancedButton->isChecked();
		advancedGroup->setVisible(is_advanced);
		obs_data_set_bool(settings, "advanced", is_advanced);
	});

	connect(streaming_title, &QToolButton::toggled, [this, advancedGroup, settings, customDelayGroup](bool checked) {
		advancedGroup->setVisible(checked && obs_data_get_bool(settings, "advanced"));
		if (customDelayGroup) {
			customDelayGroup->setVisible(checked && obs_data_get_bool(settings, "custom_delay"));
		}
	});

	if (!advanced) {
		advancedGroup->setVisible(false);
	}
	if (!customDelay && customDelayGroup) {
		customDelayGroup->setVisible(false);
	}

	advancedTabWidget->addTab(audioPage, QString::fromUtf8(obs_module_text("AudioEncoderSettings")));
	advancedGroupLayout->addWidget(advancedTabWidget, 1);

	outputLayout->addWidget(advancedButton);

	outputLayout->addRow(advancedGroup);

	if (isNew) {
		canvasCombo->show();
		canvasCombo->setFocus();
		//canvasCombo->setFocus(Qt::OtherFocusReason);
	}
}

bool OBSBasicSettings::UpdateVideoEncoderIndexCombo(QComboBox *videoEncoderIndex, obs_data_t *settings, obs_data_array_t *outputs)
{
	if (!videoEncoderIndex || !settings || !outputs) {
		return false;
	}

	const int savedVideoEncoderIndex = (int)obs_data_get_int(settings, "video_encoder_index");
	QSignalBlocker signalBlocker(videoEncoderIndex);

	videoEncoderIndex->clear();

	auto output_video_encoder = obs_data_get_string(settings, "output_video_encoder");
	if (output_video_encoder && output_video_encoder[0] != '\0' && strcmp(output_video_encoder, "MainEncoder") != 0) {
		auto count = obs_data_array_count(outputs);
		for (size_t i = 0; i < count; i++) {
			auto output = obs_data_array_item(outputs, i);
			if (output == settings) {
				obs_data_release(output);
				continue;
			}
			auto name = obs_data_get_string(output, "name");
			if (name && name[0] != '\0' && strcmp(name, output_video_encoder) == 0) {
				auto video_encoders = obs_data_get_array(output, "video_encoders");
				auto encoder_count = obs_data_array_count(video_encoders);
				if (encoder_count > 1) {
					for (size_t j = 0; j < encoder_count; j++) {
						auto encoder_settings = obs_data_array_item(video_encoders, j);
						auto canvas_name = obs_data_get_string(encoder_settings, "canvas");
						if (!canvas_name || canvas_name[0] == '\0') {
							canvas_name = obs_module_text("MainCanvas");
						}
						auto description = QString::number(j + 1) + " " + QString::fromUtf8(canvas_name);

						videoEncoderIndex->addItem(description);
						obs_data_release(encoder_settings);
					}
					obs_data_array_release(video_encoders);
					obs_data_release(output);
					videoEncoderIndex->setCurrentIndex(savedVideoEncoderIndex);
					return true;
				}
				obs_data_array_release(video_encoders);
			}
			obs_data_release(output);
		}
		return false;
	}
	bool allEmpty = false;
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
	videoEncoderIndex->setCurrentIndex(savedVideoEncoderIndex);
	return true;
}

void OBSBasicSettings::AddVideoEncoderPage(QTabWidget *tabWidget, obs_data_t *settings, obs_data_array_t *outputs,
					   QComboBox *canvasCombo, int index)
{
	auto videoPage = new QWidget;
	videoPage->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	//	videoPage->setStyleSheet(pageStyle);
	//	videoPage->setProperty("page", true);
	auto videoPageLayout = new QFormLayout;
	videoPage->setLayout(videoPageLayout);

	auto outputVideoEncoder = new QComboBox;
	outputVideoEncoder->addItem(QString::fromUtf8(obs_module_text("None")), QVariant(QString::fromUtf8("")));
	videoPageLayout->addRow(QString::fromUtf8(obs_module_text("OutputVideoEncoder")), outputVideoEncoder);

	// VIDEO ENCODER
	auto videoEncoder = new QComboBox;
	videoEncoder->addItem(QString::fromUtf8(obs_module_text("DefaultEncoder")), QVariant(QString::fromUtf8("")));
	videoEncoder->setCurrentIndex(0);
	videoPageLayout->addRow(QString::fromUtf8(obs_module_text("VideoEncoder")), videoEncoder);

	QComboBox *videoEncoderIndex = nullptr;

	videoEncoderIndex = new QComboBox;
	UpdateVideoEncoderIndexCombo(videoEncoderIndex, settings, outputs);

	connect(videoEncoderIndex, &QComboBox::currentIndexChanged, [videoEncoderIndex, settings] {
		if (videoEncoderIndex->currentIndex() >= 0) {
			obs_data_set_int(settings, "video_encoder_index", videoEncoderIndex->currentIndex());
		}
	});
	videoPageLayout->addRow(QString::fromUtf8(obs_module_text("VideoEncoderIndex")), videoEncoderIndex);

	if (videoEncoderIndex->currentIndex() < 0 &&
	    !config_get_bool(obs_frontend_get_profile_config(), "Stream1", "EnableMultitrackVideo")) {
		videoPageLayout->setRowVisible(videoEncoderIndex, false);
	}

	tabWidget->insertTab(index, videoPage, QString::fromUtf8(obs_module_text("VideoEncoderSettings")));

	auto canvasComboChanged = [canvasCombo, outputVideoEncoder, settings, outputs, tabWidget, index] {
		if (canvasCombo->currentText().isEmpty()) {
			tabWidget->setTabText(index, QString::fromUtf8(obs_module_text("VideoEncoderSettings")));
		} else {
			tabWidget->setTabText(index, canvasCombo->currentText() + " " +
							     QString::fromUtf8(obs_module_text("VideoEncoderSettings")));
		}
		obs_data_set_string(settings, "canvas", canvasCombo->currentText().toUtf8().constData());
		auto canvas_name = obs_data_get_string(settings, "canvas");
		auto canvas = canvas_name[0] == '\0' ? obs_get_main_canvas() : obs_get_canvas_by_name(canvas_name);
		auto main_canvas = obs_get_main_canvas();
		outputVideoEncoder->clear();
		outputVideoEncoder->addItem(QString::fromUtf8(obs_module_text("None")), QVariant(QString::fromUtf8("")));
		if (!canvas || main_canvas == canvas) {
			outputVideoEncoder->addItem(QString::fromUtf8(obs_module_text("MainEncoder")),
						    QVariant(QString::fromUtf8("MainEncoder")));
		}
		auto count = obs_data_array_count(outputs);
		for (size_t i = 0; i < count; i++) {
			auto output = obs_data_array_item(outputs, i);
			auto name = obs_data_get_string(output, "name");
			if (name && name[0] != '\0' && strcmp(obs_data_get_string(settings, "name"), name) != 0 &&
			    strcmp(obs_data_get_string(output, "type"), "virtual_cam") != 0 &&
			    strcmp(obs_data_get_string(output, "type"), "ffmpeg") != 0) {
				outputVideoEncoder->addItem(QString::fromUtf8(name), QVariant(QString::fromUtf8(name)));
			}
			obs_data_release(output);
		}
		obs_canvas_release(main_canvas);
		obs_canvas_release(canvas);
		auto ovei = outputVideoEncoder->findData(QString::fromUtf8(obs_data_get_string(settings, "output_video_encoder")));
		if (ovei >= 0) {
			outputVideoEncoder->setCurrentIndex(ovei);
		}
	};

	connect(canvasCombo, &QComboBox::currentTextChanged, canvasComboChanged);
	canvasComboChanged();

	auto videoEncoderGroup = new QWidget();
	videoEncoderGroup->setProperty("altColor", QVariant(true));
	auto videoEncoderGroupLayout = new QFormLayout();
	videoEncoderGroup->setLayout(videoEncoderGroupLayout);
	videoPageLayout->addRow(videoEncoderGroup);

	struct obs_video_info ovi;
	obs_get_video_info(&ovi);

	auto colorFormat = new QComboBox;
	colorFormat->addItem(QString::fromUtf8(obs_module_text("Original")), QVariant(VIDEO_FORMAT_NONE));
	colorFormat->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorFormat.NV12")),
			     QVariant(VIDEO_FORMAT_NV12));
	colorFormat->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorFormat.I420")),
			     QVariant(VIDEO_FORMAT_I420));
	colorFormat->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorFormat.I444")),
			     QVariant(VIDEO_FORMAT_I444));
	colorFormat->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorFormat.P010")),
			     QVariant(VIDEO_FORMAT_P010));
	colorFormat->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorFormat.I010")),
			     QVariant(VIDEO_FORMAT_I010));
	colorFormat->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorFormat.P216")),
			     QVariant(VIDEO_FORMAT_P216));
	colorFormat->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorFormat.P416")),
			     QVariant(VIDEO_FORMAT_P416));
	colorFormat->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorFormat.BGRA")),
			     QVariant(VIDEO_FORMAT_BGRA));
	colorFormat->setCurrentIndex(colorFormat->findData(QVariant(obs_data_get_int(settings, "color_format"))));
	connect(colorFormat, &QComboBox::currentIndexChanged, [colorFormat, settings] {
		if (colorFormat->currentIndex() >= 0) {
			obs_data_set_int(settings, "color_format", colorFormat->currentData().toInt());
		}
	});
	videoEncoderGroupLayout->addRow(
		QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorFormat")), colorFormat);

	auto colorSpace = new QComboBox;
	colorSpace->addItem(QString::fromUtf8(obs_module_text("Original")), QVariant(VIDEO_CS_DEFAULT));
	colorSpace->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorSpace.sRGB")),
			    QVariant(VIDEO_CS_SRGB));
	colorSpace->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorSpace.601")),
			    QVariant(VIDEO_CS_601));
	colorSpace->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorSpace.709")),
			    QVariant(VIDEO_CS_709));
	colorSpace->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorSpace.2100PQ")),
			    QVariant(VIDEO_CS_2100_PQ));
	colorSpace->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorSpace.2100HLG")),
			    QVariant(VIDEO_CS_2100_HLG));
	colorSpace->setCurrentIndex(colorSpace->findData(QVariant(obs_data_get_int(settings, "color_space"))));
	connect(colorSpace, &QComboBox::currentIndexChanged, [colorSpace, settings] {
		if (colorSpace->currentIndex() >= 0) {
			auto cs = colorSpace->currentData().toInt();
			obs_data_set_int(settings, "color_space", cs);
		}
	});
	videoEncoderGroupLayout->addRow(
		QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorSpace")), colorSpace);

	auto colorRange = new QComboBox;
	colorRange->addItem(QString::fromUtf8(obs_module_text("Original")), QVariant(VIDEO_RANGE_DEFAULT));
	colorRange->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorRange.Partial")),
			    QVariant(VIDEO_RANGE_PARTIAL));
	colorRange->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorRange.Full")),
			    QVariant(VIDEO_RANGE_FULL));
	colorRange->setCurrentIndex(colorRange->findData(QVariant(obs_data_get_int(settings, "color_range"))));
	connect(colorRange, &QComboBox::currentIndexChanged, [colorRange, settings] {
		if (colorRange->currentIndex() >= 0) {
			obs_data_set_int(settings, "color_range", colorRange->currentData().toInt());
		}
	});
	videoEncoderGroupLayout->addRow(
		QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Advanced.Video.ColorRange")), colorRange);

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
	if (downscale_type == OBS_SCALE_BILINEAR) {
		downscale->setCurrentIndex(0);
	}
	downscale->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Video.DownscaleFilter.Area")),
			   OBS_SCALE_AREA);
	if (downscale_type == OBS_SCALE_AREA) {
		downscale->setCurrentIndex(1);
	}
	downscale->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Video.DownscaleFilter.Bicubic")),
			   OBS_SCALE_BICUBIC);
	if (downscale_type == OBS_SCALE_BICUBIC) {
		downscale->setCurrentIndex(2);
	}
	downscale->addItem(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Video.DownscaleFilter.Lanczos")),
			   OBS_SCALE_LANCZOS);
	if (downscale_type == OBS_SCALE_LANCZOS) {
		downscale->setCurrentIndex(3);
	}

	connect(downscale, &QComboBox::currentIndexChanged,
		[downscale, settings] { obs_data_set_int(settings, "scale_type", downscale->currentData().toInt()); });

	scaleLayout->addRow(QString::fromUtf8(obs_frontend_get_locale_string("Basic.Settings.Video.DownscaleFilter")), downscale);

	auto resolution = new QComboBox;
	resolution->setEditable(true);
	resolution->addItem("1280x720");
	resolution->addItem("1920x1080");
	resolution->addItem("2560x1440");
	resolution->addItem("720x1280");
	resolution->addItem("1080x1920");
	resolution->addItem("1440x2560");

	resolution->setCurrentText(QString::number(obs_data_get_int(settings, "width")) + "x" +
				   QString::number(obs_data_get_int(settings, "height")));
	if (resolution->currentText() == "0x0") {
		resolution->setCurrentText(QString::number(ovi.output_width) + "x" + QString::number(ovi.output_height));
	}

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

	auto output_type = obs_data_get_string(settings, "type");

	bool is_stream = (output_type[0] == '\0' || strcmp(output_type, "stream") == 0);

	const char *current_type = obs_data_get_string(settings, "video_encoder");
	const char *type;
	size_t idx = 0;
	while (obs_enum_encoder_types(idx++, &type)) {
		if (obs_get_encoder_type(type) != OBS_ENCODER_VIDEO) {
			continue;
		}
		uint32_t caps = obs_get_encoder_caps(type);
		if ((caps & (OBS_ENCODER_CAP_DEPRECATED | OBS_ENCODER_CAP_INTERNAL)) != 0) {
			continue;
		}
		if (is_stream) {
			const char *codec = obs_get_encoder_codec(type);
			if (astrcmpi(codec, "h264") != 0 && astrcmpi(codec, "hevc") != 0 && astrcmpi(codec, "av1") != 0) {
				continue;
			}
		}
		videoEncoder->addItem(QString::fromUtf8(obs_encoder_get_display_name(type)), QVariant(QString::fromUtf8(type)));
		if (strcmp(type, current_type) == 0) {
			videoEncoder->setCurrentIndex(videoEncoder->count() - 1);
		}
	}
	if (videoEncoder->currentIndex() <= 0) {
		videoEncoderGroup->setVisible(false);
	}

	auto ouputVideoEncoderChanged = [this, settings, outputs, outputVideoEncoder, videoEncoder, videoEncoderIndex,
					 videoEncoderGroup, videoPageLayout] {
		obs_data_set_string(settings, "output_video_encoder",
				    outputVideoEncoder->currentData().toString().toUtf8().constData());
		auto ove = obs_data_get_string(settings, "output_video_encoder");
		if (!ove || ove[0] == '\0') {
			videoPageLayout->setRowVisible(videoEncoder, true);
			QMetaObject::invokeMethod(videoEncoder, "currentIndexChanged", Q_ARG(int, videoEncoder->currentIndex()));
		} else if (strcmp(ove, "MainEncoder") == 0) {
			videoEncoder->setCurrentIndex(0);
			videoPageLayout->setRowVisible(videoEncoder, false);
			if (!videoEncoderIndex) {
			} else if (config_get_bool(obs_frontend_get_profile_config(), "Stream1", "EnableMultitrackVideo")) {
				UpdateVideoEncoderIndexCombo(videoEncoderIndex, settings, outputs);
				videoPageLayout->setRowVisible(videoEncoderIndex, true);
			} else {
				videoPageLayout->setRowVisible(videoEncoderIndex, false);
				if (videoEncoderIndex->currentIndex() != 0) {
					videoEncoderIndex->setCurrentIndex(0);
				}
			}
			videoEncoderGroup->setVisible(false);
		} else if (UpdateVideoEncoderIndexCombo(videoEncoderIndex, settings, outputs)) {
			videoPageLayout->setRowVisible(videoEncoderIndex, true);
			videoPageLayout->setRowVisible(videoEncoder, false);
			videoEncoderGroup->setVisible(false);
		} else {
			videoPageLayout->setRowVisible(videoEncoder, false);
			videoPageLayout->setRowVisible(videoEncoderIndex, false);
			videoEncoderGroup->setVisible(false);
		}
	};
	connect(outputVideoEncoder, &QComboBox::currentTextChanged, ouputVideoEncoderChanged);
	connect(videoEncoder, &QComboBox::currentIndexChanged,
		[this, videoPageLayout, videoEncoder, videoEncoderIndex, videoEncoderGroup, videoEncoderGroupLayout, settings,
		 outputs, videoPage] {
			auto encoder_string = videoEncoder->currentData().toString().toUtf8();
			auto encoder = encoder_string.constData();
			const bool encoder_changed = strcmp(obs_data_get_string(settings, "video_encoder"), encoder) != 0;
			if (encoder_changed) {
				obs_data_set_string(settings, "video_encoder", encoder);
			}
			if (!encoder || encoder[0] == '\0') {
				auto canvas = obs_data_get_string(settings, "canvas");
				bool main = !canvas || canvas[0] == '\0';
				if (!main) {
					auto mc = obs_get_main_canvas();
					if (strcmp(obs_canvas_get_name(mc), canvas) == 0) {
						main = true;
					}
					obs_canvas_release(mc);
				}
				if (!videoEncoderIndex) {
				} else if (main &&
					   config_get_bool(obs_frontend_get_profile_config(), "Stream1", "EnableMultitrackVideo")) {
					videoPageLayout->setRowVisible(videoEncoderIndex, true);
				} else if (!main && UpdateVideoEncoderIndexCombo(videoEncoderIndex, settings, outputs)) {
					videoPageLayout->setRowVisible(videoEncoderIndex, true);
				} else {
					videoPageLayout->setRowVisible(videoEncoderIndex, false);
					if (videoEncoderIndex->currentIndex() != 0) {
						videoEncoderIndex->setCurrentIndex(0);
					}
				}
				videoEncoderGroup->setVisible(false);
			} else {
				if (videoEncoderIndex) {
					videoPageLayout->setRowVisible(videoEncoderIndex, false);
				}
				if (!videoEncoderGroup->isVisibleTo(videoPage)) {
					videoEncoderGroup->setVisible(true);
				}
				auto t = video_encoder_properties.find(videoPage);
				if (t != video_encoder_properties.end()) {
					obs_properties_destroy(t->second);
					video_encoder_properties.erase(t);
				}
				for (int i = videoEncoderGroupLayout->rowCount() - 1; i >= 5; i--) {
					videoEncoderGroupLayout->removeRow(i);
				}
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
				video_encoder_properties[videoPage] = stream_encoder_properties;

				obs_property_t *property = obs_properties_first(stream_encoder_properties);
				while (property) {
					AddProperty(stream_encoder_properties, property, ves, videoEncoderGroupLayout);
					obs_property_next(&property);
				}
				obs_data_release(ves);
			}
		});

	ouputVideoEncoderChanged();
}

void OBSBasicSettings::AddStream()
{
	QStringList otherNames;
	obs_data_array_enum(
		extra_outputs,
		[](obs_data_t *data2, void *param) {
			((QStringList *)param)->append(QString::fromUtf8(obs_data_get_string(data2, "name")));
		},
		&otherNames);
	otherNames.removeDuplicates();
	auto outputDialog = new StreamOutputDialog(this, otherNames);

	outputDialog->setWindowModality(Qt::WindowModal);
	outputDialog->setModal(true);

	if (outputDialog->exec() == QDialog::Accepted) {
		// create a new output
		if (!extra_outputs) {
			return;
		}
		auto s = obs_data_create();
		obs_data_set_bool(s, "enabled", true);
		obs_data_set_bool(s, "expanded", true);
		obs_data_set_string(s, "type", "stream");
		obs_data_set_string(s, "name", outputDialog->outputName.toUtf8().constData());
		obs_data_set_string(s, "stream_server", outputDialog->outputServer.toUtf8().constData());
		obs_data_set_string(s, "stream_key", outputDialog->outputKey.toUtf8().constData());
		obs_data_array_push_back(extra_outputs, s);
		AddOutput(outputsLayout, s, extra_outputs, true);
		obs_data_release(s);
	}

	delete outputDialog;
}

void OBSBasicSettings::AddRecord(bool backtrack)
{
	QStringList otherNames;
	obs_data_array_enum(
		extra_outputs,
		[](obs_data_t *data2, void *param) {
			((QStringList *)param)->append(QString::fromUtf8(obs_data_get_string(data2, "name")));
		},
		&otherNames);
	otherNames.removeDuplicates();
	auto outputDialog = new RecordOutputDialog(this, otherNames, backtrack);

	outputDialog->setWindowModality(Qt::WindowModal);
	outputDialog->setModal(true);

	if (outputDialog->exec() == QDialog::Accepted) {
		// create a new output
		if (!extra_outputs) {
			return;
		}
		auto s = obs_data_create();
		obs_data_set_bool(s, "enabled", true);
		obs_data_set_bool(s, "expanded", true);
		obs_data_set_string(s, "type", backtrack ? "backtrack" : "record");
		obs_data_set_string(s, "name", outputDialog->outputName.toUtf8().constData());
		obs_data_set_string(s, "path", outputDialog->recordPath.toUtf8().constData());
		obs_data_set_string(s, "filename", outputDialog->filenameFormat.toUtf8().constData());
		obs_data_set_string(s, "format", outputDialog->fileFormat.toUtf8().constData());
		obs_data_set_int(s, "max_size_mb", outputDialog->maxSize);
		obs_data_set_int(s, "max_time_sec", outputDialog->maxTime);
		obs_data_array_push_back(extra_outputs, s);
		AddOutput(outputsLayout, s, extra_outputs, true);
		obs_data_release(s);
	}

	delete outputDialog;
}

void OBSBasicSettings::AddVirtualCam()
{
	QStringList otherNames;
	obs_data_array_enum(
		extra_outputs,
		[](obs_data_t *data2, void *param) {
			((QStringList *)param)->append(QString::fromUtf8(obs_data_get_string(data2, "name")));
		},
		&otherNames);
	otherNames.removeDuplicates();

	std::string name = obs_module_text("VirtualCamera");
	while (true) {
		if (!NameDialog::AskForName(this, QString::fromUtf8(obs_module_text("OutputName")), name)) {
			break;
		}

		if (otherNames.contains(QString::fromUtf8(name))) {
			continue;
		}

		auto s = obs_data_create();
		obs_data_set_bool(s, "enabled", true);
		obs_data_set_bool(s, "expanded", true);
		obs_data_set_string(s, "type", "virtual_cam");
		obs_data_set_string(s, "name", name.c_str());
		obs_data_array_push_back(extra_outputs, s);
		AddOutput(outputsLayout, s, extra_outputs, true);
		obs_data_release(s);
		break;
	}
}

void OBSBasicSettings::AddFfmpeg()
{
	QStringList otherNames;
	obs_data_array_enum(
		extra_outputs,
		[](obs_data_t *data2, void *param) {
			((QStringList *)param)->append(QString::fromUtf8(obs_data_get_string(data2, "name")));
		},
		&otherNames);
	otherNames.removeDuplicates();
	auto outputDialog = new FfmpegOutputDialog(this, otherNames);

	outputDialog->setWindowModality(Qt::WindowModal);
	outputDialog->setModal(true);

	if (outputDialog->exec() == QDialog::Accepted) {
		// create a new output
		if (!extra_outputs) {
			return;
		}
		auto s = obs_data_create();
		obs_data_set_bool(s, "enabled", true);
		obs_data_set_bool(s, "expanded", true);
		obs_data_set_string(s, "type", "ffmpeg");
		outputDialog->SaveSettings(s);

		obs_data_array_push_back(extra_outputs, s);
		AddOutput(outputsLayout, s, extra_outputs, true);
		obs_data_release(s);
	}

	delete outputDialog;
}

obs_hotkey_t *OBSBasicSettings::GetHotkeyByName(const char *name)
{
	struct find_hotkey {
		obs_hotkey_t *hotkey;
		const char *name;
	};
	find_hotkey t = {};
	t.name = name;
	obs_enum_hotkeys(
		[](void *param, obs_hotkey_id id, obs_hotkey_t *key) {
			UNUSED_PARAMETER(id);
			const auto hp = (struct find_hotkey *)param;
			const auto hn = obs_hotkey_get_name(key);
			if (strcmp(hp->name, hn) == 0) {
				hp->hotkey = key;
			}
			return true;
		},
		&t);
	return t.hotkey;
}

std::vector<obs_key_combination_t> OBSBasicSettings::GetCombosForHotkey(obs_hotkey_id hotkey)
{
	struct find_combos {
		obs_hotkey_id hotkey;
		std::vector<obs_key_combination_t> combos;
	};
	find_combos t = {hotkey, {}};
	obs_enum_hotkey_bindings(
		[](void *param, size_t idx, obs_hotkey_binding_t *binding) {
			UNUSED_PARAMETER(idx);
			auto fc = (struct find_combos *)param;
			if (fc->hotkey == obs_hotkey_binding_get_hotkey_id(binding)) {
				fc->combos.push_back(obs_hotkey_binding_get_key_combination(binding));
			}
			return true;
		},
		&t);
	return t.combos;
}

void OBSBasicSettings::SaveHotkeys()
{
	for (auto &hw : hotkeys) {
		hw->Save();
	}
}
