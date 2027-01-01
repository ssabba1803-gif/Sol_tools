#pragma once

#include <QHostAddress>
#include <QList>
#include <QString>
#include <QUrl>

// Guard for the "이미지 표시" remote image loader: loopback, private,
// link-local and reserved destinations are refused (literal IPs, localhost
// names and host names that resolve to such an address) so a mail cannot
// make Sol Mail probe the local network or the company intranet.
namespace remimg {

bool isPrivateOrLoopback(const QHostAddress& addr);
bool isBlockedHostName(const QString& host);
bool isAllowedUrl(const QUrl& url);
// True when the list is empty (resolution failed) or any address is private.
bool anyBlockedAddress(const QList<QHostAddress>& addrs);

}  // namespace remimg
