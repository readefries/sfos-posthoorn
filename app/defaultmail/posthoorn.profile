# -*- mode: sh -*-

# Firejail profile for /usr/bin/posthoorn, from posthoorn-default-mail: answering the mail
# app's D-Bus service in place of Jolla's Mail, so new-mail notifications and mailto: links open
# Posthoorn.
dbus-user.own com.jolla.email.ui

# Also as Jolla's Mail could: mailing a picture or file of an MMS from Messages' sharing menu.
# Those files are in the message history's directory, which the sandbox hides; only the
# attachments are let in, read-only, not the history's database next to them.
whitelist ${HOME}/.local/share/commhistory/data
read-only ${HOME}/.local/share/commhistory/data
