include(../common.pri)

TARGET = posthoorn
CONFIG += sailfishapp
# Answering mail notifications and links, see MailUiService, and the sharing menu, see ShareService.
QT += dbus
# Building outgoing mail; the rest goes through the Nemo.Email QML plugin.
PKGCONFIG += QmfClient QmfMessageServer

include(../core/core.pri)

HEADERS += \
    src/addresses.h \
    src/appstate.h \
    src/archivefolders.h \
    src/deletion.h \
    src/devicelock.h \
    src/gpgjob.h \
    src/imappartfetcher.h \
    src/imapsession.h \
    src/links.h \
    src/mailuiservice.h \
    src/messagebody.h \
    src/messageflags.h \
    src/pgpkeys.h \
    src/pgpmessage.h \
    src/outgoingmessage.h \
    src/passphrasecache.h \
    src/sendingaddresses.h \
    src/shareservice.h \
    src/signatures.h \
    src/snoozes.h \
    src/unifiedmessagelistmodel.h
SOURCES += \
    src/appstate.cpp \
    src/deletion.cpp \
    src/archivefolders.cpp \
    src/devicelock.cpp \
    src/gpgjob.cpp \
    src/imappartfetcher.cpp \
    src/imapsession.cpp \
    src/mailuiservice.cpp \
    src/main.cpp \
    src/messagebody.cpp \
    src/outgoingmessage.cpp \
    src/passphrasecache.cpp \
    src/pgpkeys.cpp \
    src/pgpmessage.cpp \
    src/sendingaddresses.cpp \
    src/shareservice.cpp \
    src/signatures.cpp \
    src/snoozes.cpp \
    src/unifiedmessagelistmodel.cpp

SAILFISHAPP_ICONS = 86x86 108x108 128x128 172x172

# Translations: qsTr() in qml/ and tr() in src/, collected by lupdate into translations/posthoorn.ts
# (the source, in English) and the files below. libsailfishapp loads the one for the phone's
# language.
CONFIG += sailfishapp_i18n
# posthoorn-en.ts only has the plurals ("1 folder", "2 folders"); the rest is the source text.
TRANSLATIONS += \
    translations/posthoorn-en.ts \
    translations/posthoorn-fr.ts

# For the posthoorn-default-mail package: in place of Jolla's Mail, mail notifications and mailto:
# links open Posthoorn (see MailUiService).
defaultmail_service.files = defaultmail/com.jolla.email.ui.service
defaultmail_service.path = /usr/share/dbus-1/services
defaultmail_profile.files = defaultmail/posthoorn.profile
defaultmail_profile.path = /etc/sailjail/permissions
defaultmail_mailto.files = defaultmail/posthoorn-mailto.desktop
defaultmail_mailto.path = /usr/share/applications
INSTALLS += defaultmail_service defaultmail_profile defaultmail_mailto

# posthoorn-gpg-agent: gpg-agent outside the sandbox, so it can keep the passphrase after the app
# closes (see GpgJob::setUpSystemAgent()). The spec enables the socket.
systemd_units.files = systemd/posthoorn-gpg-agent.socket systemd/posthoorn-gpg-agent.service \
    systemd/posthoorn-forget-on-lock.service
systemd_units.path = /usr/lib/systemd/user
INSTALLS += systemd_units

DISTFILES += \
    posthoorn.desktop \
    qml/posthoorn.qml \
    qml/cover/CoverPage.qml \
    qml/pages/AccountsPage.qml \
    qml/pages/AttachmentItem.qml \
    qml/pages/ComposePage.qml \
    qml/pages/FolderItem.qml \
    qml/pages/KeysPage.qml \
    qml/pages/FoldersPage.qml \
    qml/pages/MessagesPage.qml \
    qml/pages/MessagePage.qml \
    qml/pages/MoveToPage.qml \
    qml/pages/OpenLinkDialog.qml \
    qml/pages/PassphraseDialog.qml \
    qml/pages/PgpStatus.qml \
    qml/pages/ReplyAddressesPage.qml \
    qml/pages/ReceivedAttachmentItem.qml \
    qml/pages/SettingsPage.qml \
    qml/pages/SignatureDialog.qml \
    qml/pages/SignaturesPage.qml \
    qml/pages/SnoozePage.qml \
    qml/pages/SortPage.qml \
    qml/pages/VirtualFolderItem.qml \
    qml/pages/UnifiedFoldersPage.qml
