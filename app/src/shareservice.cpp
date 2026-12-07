// SPDX-License-Identifier: AGPL-3.0-or-later
#include "shareservice.h"

#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusUnixFileDescriptor>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QUrl>

namespace {

const QString objectPath = QStringLiteral("/share/mail");

// Nested containers arrive from D-Bus as QDBusArgument.
QVariantList toList(const QVariant &value)
{
    if (value.userType() == qMetaTypeId<QDBusArgument>())
        return qdbus_cast<QVariantList>(value.value<QDBusArgument>());
    if (value.type() == QVariant::StringList || value.type() == QVariant::List)
        return value.toList();
    if (value.isValid())
        return QVariantList() << value;
    return QVariantList();
}

QVariantMap toMap(const QVariant &value)
{
    if (value.userType() == qMetaTypeId<QDBusArgument>())
        return qdbus_cast<QVariantMap>(value.value<QDBusArgument>());
    return value.toMap();
}

QVariantMap fileEntry(const QFileInfo &info)
{
    QVariantMap entry;
    entry.insert(QStringLiteral("fileName"), info.fileName());
    entry.insert(QStringLiteral("filePath"), info.absoluteFilePath());
    // A double: QML's list models don't take 64-bit integers.
    entry.insert(QStringLiteral("fileSize"), double(info.size()));
    return entry;
}

// A file of its own directory below dataDir, so that it keeps its name; empty when that fails.
QString newFilePath(const QString &dataDir, const QString &name)
{
    if (!QDir().mkpath(dataDir))
        return QString();
    QTemporaryDir dir(dataDir + QStringLiteral("/XXXXXX"));
    dir.setAutoRemove(false);
    if (!dir.isValid())
        return QString();
    // Only the name: nothing shared gets to choose where it's written.
    QString fileName = QFileInfo(name).fileName();
    if (fileName.isEmpty())
        fileName = QStringLiteral("shared");
    return dir.path() + QLatin1Char('/') + fileName;
}

bool writeData(const QString &path, const QByteArray &data)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
}

bool copyDescriptor(const QString &path, const QDBusUnixFileDescriptor &descriptor)
{
    QFile in;
    QFile out(path);
    if (!descriptor.isValid() || !in.open(descriptor.fileDescriptor(), QIODevice::ReadOnly)
            || !out.open(QIODevice::WriteOnly))
        return false;
    char buffer[65536];
    qint64 count;
    while ((count = in.read(buffer, sizeof buffer)) > 0) {
        if (out.write(buffer, count) != count)
            return false;
    }
    return count == 0;
}

void addParagraph(QString *text, const QString &paragraph)
{
    if (paragraph.isEmpty())
        return;
    if (!text->isEmpty())
        text->append(QStringLiteral("\n\n"));
    text->append(paragraph);
}

} // namespace

ShareService::ShareService(QObject *parent)
    : QObject(parent)
    , m_dataDir(QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QStringLiteral("/shared"))
{
    // Left from earlier runs: the mail they were for has its own copy in the mail store by now.
    QDir(m_dataDir).removeRecursively();

    const QString serviceName = QCoreApplication::organizationName() + QLatin1Char('.')
            + QCoreApplication::applicationName();
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.registerObject(objectPath, this, QDBusConnection::ExportScriptableSlots)
            || !bus.registerService(serviceName))
        qWarning() << "Not in the sharing menu:" << serviceName << "couldn't be registered";
}

ShareService::Content ShareService::sortOut(const QVariantList &resources, const QString &dataDir)
{
    Content content;
    for (const QVariant &resource : resources) {
        // A file: its path or file: URL.
        if (resource.type() == QVariant::String || resource.type() == QVariant::Url) {
            const QString text = resource.toString();
            const QUrl url(text);
            const QFileInfo info(url.isLocalFile() ? url.toLocalFile() : text);
            if (info.isFile() && info.isReadable())
                content.files.append(fileEntry(info));
            else
                ++content.unreadable;
            continue;
        }

        const QVariantMap map = toMap(resource);
        const QString name = map.value(QStringLiteral("name")).toString();
        const QString type = map.value(QStringLiteral("type")).toString();
        const QVariant data = map.value(QStringLiteral("data"));
        const QVariant descriptor = map.value(QStringLiteral("fileDescriptor"));

        // A file handed over open, as the system's own mail sharing gets them.
        if (descriptor.userType() == qMetaTypeId<QDBusUnixFileDescriptor>()) {
            const QString path = newFilePath(dataDir, name);
            if (!path.isEmpty() && copyDescriptor(path, descriptor.value<QDBusUnixFileDescriptor>()))
                content.files.append(fileEntry(QFileInfo(path)));
            else
                ++content.unreadable;
            continue;
        }

        // Content of a file that doesn't exist as one, like a contact's vCard.
        if (data.isValid() && !name.isEmpty()) {
            const QString path = newFilePath(dataDir, name);
            const QByteArray bytes = data.type() == QVariant::ByteArray ? data.toByteArray()
                                                                        : data.toString().toUtf8();
            if (!path.isEmpty() && writeData(path, bytes))
                content.files.append(fileEntry(QFileInfo(path)));
            else
                ++content.unreadable;
            continue;
        }

        // Text, or a link as the browser shares it: its address in "status", the page's title
        // in "linkTitle".
        const QString title = map.value(QStringLiteral("linkTitle")).toString().trimmed();
        if (content.subject.isEmpty())
            content.subject = title;
        else
            addParagraph(&content.body, title);
        addParagraph(&content.body, map.value(QStringLiteral("status")).toString().trimmed());
        if (type.startsWith(QStringLiteral("text/")) || type.isEmpty())
            addParagraph(&content.body, data.toString().trimmed());
    }
    return content;
}

void ShareService::share(const QVariantMap &configuration)
{
    const Content content = sortOut(toList(configuration.value(QStringLiteral("resources"))), m_dataDir);
    QString subject = content.subject;
    if (subject.isEmpty())
        subject = configuration.value(QStringLiteral("title")).toString();
    emit shareRequested(content.files, subject, content.body, content.unreadable);
}
