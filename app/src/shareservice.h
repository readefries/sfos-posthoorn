// SPDX-License-Identifier: AGPL-3.0-or-later
#ifndef SHARESERVICE_H
#define SHARESERVICE_H

#include <qdbusmacros.h>
#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

// Posthoorn in the system's sharing menu, as the Share singleton: the "mail" method of
// posthoorn.desktop (X-Share-Methods). The menu calls org.sailfishos.share.share() at
// /share/mail of the app's own D-Bus name, OrganizationName.ApplicationName, which the sandbox
// lets it own; ExecDBus in posthoorn.desktop starts the app for the call when it isn't running.
//
// What was shared is passed on to QML as a new mail: files to attach, and text or a link for the
// body. Content that comes as data instead of a file (a contact's vCard) is written to a file in
// the cache first.
class ShareService : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sailfishos.share")

public:
    explicit ShareService(QObject *parent = nullptr);

    // What share() got, sorted out.
    struct Content {
        // fileName, filePath, fileSize each, as the composer lists files to attach.
        QVariantList files;
        QString subject;
        QString body;
        // Files that can't be read from the app's sandbox, or that aren't there.
        int unreadable = 0;
    };
    // Files given as data are written below dataDir.
    static Content sortOut(const QVariantList &resources, const QString &dataDir);

public slots:
    Q_SCRIPTABLE void share(const QVariantMap &configuration);

signals:
    void shareRequested(const QVariantList &files, const QString &subject, const QString &body,
                        int unreadable);

private:
    QString m_dataDir;
};

#endif // SHARESERVICE_H
