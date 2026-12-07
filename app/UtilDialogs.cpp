#include "UtilDialogs.hpp"
#include <QFileDialog>
#include <QErrorMessage>
#include <QCborMap>
#include <QJsonObject>
#include <QCoreApplication>
#include <QFile>

namespace Util
{

void saveJson(const QJsonDocument &json)
{
	auto fileName = QFileDialog::getSaveFileName(nullptr,"Open JSON file",QCoreApplication::applicationDirPath(),QStringLiteral("JSON files and CBOR binaries ( *.json *.cbor )"));
	if(fileName.isNull() || fileName.isEmpty()) return;
	bool isBinary;
	if(fileName.endsWith(".cbor")) isBinary = true;
	else if(fileName.endsWith(".json")) isBinary = false;
	else {
		QErrorMessage err(nullptr);
		err.showMessage(QStringLiteral("The file must be either CBOR-binary or human-readable JSON!"));
		return;
	}
	QFile saveFile(fileName);
	if (!saveFile.open(QIODevice::WriteOnly)) {
		QErrorMessage err(nullptr);
		err.showMessage(QStringLiteral("Couldn't open file for writing."));
		return;
	}
	saveFile.write(isBinary ? QCborValue::fromJsonValue(json.object()).toCbor() : json.toJson());
}

void loadJson(QJsonDocument &json)
{
	auto fileName = QFileDialog::getOpenFileName(nullptr,"Open JSON file",QCoreApplication::applicationDirPath(),QStringLiteral("JSON files and CBOR binaries ( *.json *.cbor )"));
	if(fileName.isNull() || fileName.isEmpty()) return;
	bool isBinary;
	if(fileName.endsWith(".cbor")) isBinary = true;
	else if(fileName.endsWith(".json")) isBinary = false;
	else {
		QErrorMessage err(nullptr);
		err.showMessage(QStringLiteral("The file must be either CBOR-binary or human-readable JSON!"));
		return;
	}
	QFile loadFile(fileName);
	if (!loadFile.open(QIODevice::ReadOnly)) {
		QErrorMessage err(nullptr);
		err.showMessage(QStringLiteral("Couldn't open file for reading."));
		return;
	}
	QByteArray saveData = loadFile.readAll();
	json = (isBinary ? QJsonDocument(QCborValue::fromCbor(saveData).toMap().toJsonObject()) : QJsonDocument::fromJson(saveData));
}

QJsonDocument loadJson()
{
	QJsonDocument tmp;
	loadJson(tmp);
	return tmp;
}

}
