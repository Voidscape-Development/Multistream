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

	obs_data_array_t *servicesData = nullptr;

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

public:
	OutputDialog(QDialog *parent, QStringList otherNames);
	OutputDialog(QDialog *parent, QString name, QString server, QString key, QStringList otherNames, bool edit = true);
	~OutputDialog();

	QString outputName;
	QString outputServer;
	QString outputKey;
};
