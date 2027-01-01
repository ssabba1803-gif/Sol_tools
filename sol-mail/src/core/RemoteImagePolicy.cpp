#include "core/RemoteImagePolicy.h"

namespace remimg {

namespace {

bool isLocalV6(const Q_IPV6ADDR& v6) {
  const bool uniqueLocal = (v6.c[0] & 0xfe) == 0xfc;  // fc00::/7
  const bool linkLocal = v6.c[0] == 0xfe && (v6.c[1] & 0xc0) == 0x80;
  const bool multicast = v6.c[0] == 0xff;             // ff00::/8
  return uniqueLocal || linkLocal || multicast;
}

bool isLoopbackOrAnyV6(const Q_IPV6ADDR& v6) {
  for (int i = 0; i < 15; ++i) {
    if (v6.c[i] != 0) {
      return false;
    }
  }
  return v6.c[15] <= 1;  // ::  and  ::1
}

bool isPrivateV4(quint32 v4) {
  const quint32 a = (v4 >> 24) & 0xff;
  const quint32 b = (v4 >> 16) & 0xff;
  if (a == 0 || a == 10 || a == 127) {
    return true;
  }
  if (a == 169 && b == 254) {
    return true;  // link-local / cloud metadata
  }
  if (a == 172 && b >= 16 && b <= 31) {
    return true;
  }
  if (a == 192 && b == 168) {
    return true;
  }
  return a >= 224;  // multicast and reserved
}

}  // namespace

bool isPrivateOrLoopback(const QHostAddress& addr) {
  bool ok = false;
  const quint32 v4 = addr.toIPv4Address(&ok);
  if (ok) {
    return isPrivateV4(v4);
  }
  if (addr.protocol() != QAbstractSocket::IPv6Protocol) {
    return true;  // unknown protocol: fail closed
  }
  const Q_IPV6ADDR v6 = addr.toIPv6Address();
  return isLoopbackOrAnyV6(v6) || isLocalV6(v6);
}

bool isBlockedHostName(const QString& host) {
  QString h = host.trimmed().toLower();
  while (h.endsWith(QLatin1Char('.'))) {
    h.chop(1);
  }
  if (h.isEmpty() || h == QStringLiteral("localhost") ||
      h.endsWith(QStringLiteral(".localhost"))) {
    return true;
  }
  QHostAddress literal;
  if (literal.setAddress(h)) {
    return isPrivateOrLoopback(literal);
  }
  return false;
}

bool isAllowedUrl(const QUrl& url) {
  if (!url.isValid()) {
    return false;
  }
  const QString scheme = url.scheme().toLower();
  if (scheme != QStringLiteral("http") && scheme != QStringLiteral("https")) {
    return false;
  }
  if (!url.userInfo().isEmpty()) {
    return false;
  }
  const QString host = url.host();
  if (host.isEmpty()) {
    return false;
  }
  return !isBlockedHostName(host);
}

bool anyBlockedAddress(const QList<QHostAddress>& addrs) {
  if (addrs.isEmpty()) {
    return true;
  }
  for (const QHostAddress& a : addrs) {
    if (isPrivateOrLoopback(a)) {
      return true;
    }
  }
  return false;
}

}  // namespace remimg
