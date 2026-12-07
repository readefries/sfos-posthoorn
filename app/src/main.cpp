// SPDX-License-Identifier: AGPL-3.0-or-later
//
// posthoorn: the UI. Mail itself is handled by the Qt Messaging Framework's messageserver, which
// the app talks to through the Nemo.Email QML plugin.

#include "addresses.h"
#include "appstate.h"
#include "archivefolders.h"
#include "deletion.h"
#include "links.h"
#include "mailuiservice.h"
#include "messagebody.h"
#include "messageflags.h"
#include "pgpkeys.h"
#include "pgpmessage.h"
#include "outgoingmessage.h"
#include "passphrasecache.h"
#include "sendingaddresses.h"
#include "shareservice.h"
#include "signatures.h"
#include "snoozes.h"
#include "unifiedmessagelistmodel.h"

#include <sailfishapp.h>

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QLoggingCategory>
#include <QQmlEngine>
#include <QQuickView>
#include <QScopedPointer>
#include <QStandardPaths>

namespace {

QFile *logFile = nullptr;
QtMessageHandler previousHandler = nullptr;

// Also writes everything to ~/.cache/nl.readefries/posthoorn/posthoorn.log: started from the
// launcher, the app's output ends up in a journal that's only readable as root.
void logToFile(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    if (logFile) {
        static const char *const levels[] = { "D", "W", "C", "F", "I" };
        const QString line = QStringLiteral("%1 [%2] %3: %4\n")
                .arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz")),
                     QLatin1String(levels[type]),
                     QLatin1String(context.category),
                     message);
        logFile->write(line.toUtf8());
        logFile->flush();
    }
    if (previousHandler)
        previousHandler(type, context, message);
}

void startFileLog()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    QDir().mkpath(dir);
    logFile = new QFile(dir + QStringLiteral("/posthoorn.log"));
    if (!logFile->open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        delete logFile;
        logFile = nullptr;
        return;
    }
    previousHandler = qInstallMessageHandler(logToFile);
}

} // namespace

int main(int argc, char *argv[])
{
    // Must match OrganizationName and ApplicationName in posthoorn.desktop.
    QCoreApplication::setOrganizationName(QStringLiteral("nl.readefries"));
    QCoreApplication::setApplicationName(QStringLiteral("posthoorn"));

    // The posthoorn-forget-on-lock service, without the UI.
    if (argc > 1 && qstrcmp(argv[1], "--forget-on-lock") == 0) {
        QCoreApplication app(argc, argv);
        return PassphraseCache::watchDeviceLock();
    }

    QScopedPointer<QGuiApplication> app(SailfishApp::application(argc, argv));
    app->setApplicationVersion(QStringLiteral(POSTHOORN_VERSION));

    startFileLog();
    // The email plugin only logs warnings by default.
    QLoggingCategory::setFilterRules(QStringLiteral("org.nemomobile.email.debug=true"));

    qmlRegisterType<MessageBody>("Posthoorn", 1, 0, "MessageBody");
    qmlRegisterType<OutgoingMessage>("Posthoorn", 1, 0, "OutgoingMessage");
    qmlRegisterType<PgpMessage>("Posthoorn", 1, 0, "PgpMessage");
    qmlRegisterType<PgpKeys>("Posthoorn", 1, 0, "PgpKeys");
    qmlRegisterType<UnifiedMessageListModel>("Posthoorn", 1, 0, "UnifiedMessageListModel");
    qmlRegisterSingletonType<AppState>("Posthoorn", 1, 0, "AppState",
                                       [](QQmlEngine *, QJSEngine *) -> QObject * {
                                           return new AppState;
                                       });
    qmlRegisterSingletonType<ArchiveFolders>("Posthoorn", 1, 0, "ArchiveFolders",
                                             [](QQmlEngine *, QJSEngine *) -> QObject * {
                                                 return new ArchiveFolders;
                                             });
    qmlRegisterSingletonType<Deletion>("Posthoorn", 1, 0, "Deletion",
                                       [](QQmlEngine *, QJSEngine *) -> QObject * {
                                           return new Deletion;
                                       });
    qmlRegisterSingletonType<MessageFlags>("Posthoorn", 1, 0, "MessageFlags",
                                           [](QQmlEngine *, QJSEngine *) -> QObject * {
                                               return new MessageFlags;
                                           });
    qmlRegisterSingletonType<Snoozes>("Posthoorn", 1, 0, "Snoozes",
                                      [](QQmlEngine *, QJSEngine *) -> QObject * {
                                          return new Snoozes;
                                      });
    qmlRegisterSingletonType<SendingAddresses>("Posthoorn", 1, 0, "SendingAddresses",
                                               [](QQmlEngine *, QJSEngine *) -> QObject * {
                                                   return new SendingAddresses;
                                               });
    qmlRegisterSingletonType<Signatures>("Posthoorn", 1, 0, "Signatures",
                                         [](QQmlEngine *, QJSEngine *) -> QObject * {
                                             return new Signatures;
                                         });
    qmlRegisterSingletonType<Links>("Posthoorn", 1, 0, "Links",
                                    [](QQmlEngine *, QJSEngine *) -> QObject * {
                                        return new Links;
                                    });
    qmlRegisterSingletonType<Addresses>("Posthoorn", 1, 0, "Addresses",
                                        [](QQmlEngine *, QJSEngine *) -> QObject * {
                                            return new Addresses;
                                        });

    // Before QML: a call that started the app is handled once the event loop runs, when QML is
    // there to take it.
    static MailUiService *mailUi = new MailUiService(app.data());
    qmlRegisterSingletonType<MailUiService>("Posthoorn", 1, 0, "MailUi",
                                            [](QQmlEngine *, QJSEngine *) -> QObject * {
                                                QQmlEngine::setObjectOwnership(mailUi, QQmlEngine::CppOwnership);
                                                return mailUi;
                                            });

    // The same for what the sharing menu sends.
    static ShareService *share = new ShareService(app.data());
    qmlRegisterSingletonType<ShareService>("Posthoorn", 1, 0, "Share",
                                           [](QQmlEngine *, QJSEngine *) -> QObject * {
                                               QQmlEngine::setObjectOwnership(share, QQmlEngine::CppOwnership);
                                               return share;
                                           });

    // Before any gpg job, which asks it for the passphrase.
    static PassphraseCache *passphraseCache = new PassphraseCache(app.data());
    QObject::connect(app.data(), &QCoreApplication::aboutToQuit, passphraseCache, &PassphraseCache::close);
    qmlRegisterSingletonType<PassphraseCache>("Posthoorn", 1, 0, "PassphraseCache",
                                              [](QQmlEngine *, QJSEngine *) -> QObject * {
                                                  QQmlEngine::setObjectOwnership(passphraseCache, QQmlEngine::CppOwnership);
                                                  return passphraseCache;
                                              });

    QScopedPointer<QQuickView> view(SailfishApp::createView());
    view->setSource(SailfishApp::pathToMainQml());
    view->show();
    return app->exec();
}
