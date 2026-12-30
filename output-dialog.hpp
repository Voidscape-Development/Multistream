#pragma once

#include <QDialog>
#include <QWidget>
#include <QStackedWidget>
#include <QToolButton>
#include <QComboBox>
#include <QPushButton>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QString>
#include "obs-data.h"

class OutputDialog : public QDialog {
	Q_OBJECT
private:
	QWidget *WizardServicePage();

	QToolButton *selectionButton(std::string title, int platform);
	QWidget *WizardInfoPage(int platform, bool edit = false);

	void resetOutputs();
	void validateOutputs(QPushButton *confirmButton);

	// Generators
	QLineEdit *generateOutputNameField(std::string text, QPushButton *confirmButton, bool edit = false);
	QLineEdit *generateOutputServerField(QPushButton *confirmButton, bool locked, bool edit = false);
	QComboBox *generateOutputServerCombo(std::string service, QPushButton *confirmButton, bool edit = false);
	QLineEdit *generateOutputKeyField(QPushButton *confirmButton, bool edit = false);
	QHBoxLayout *generateWizardButtonLayout(QPushButton *confirmButton, QPushButton *serviceButton, bool edit);
	QPushButton *generateBackButton();

	QStackedWidget *stackedWidget = nullptr;
	QStringList otherNames;
	bool allowRecord;
	bool record = false;

public:
	// Adds an output, or edits the one given
	OutputDialog(QDialog *parent, QStringList otherNames, bool allowRecord, obs_data_t *output = nullptr);
	void apply(obs_data_t *output);

	QString outputName;
	QString outputServer; // of a recording: its folder
	QString outputKey;    // of a recording: its format
};
