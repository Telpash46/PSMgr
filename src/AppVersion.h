#pragma once

#include <QString>

namespace AppVersion {

// Keep this in sync with public/version.json on get.psmgr.pp.ua.
inline QString current()
{
    return QStringLiteral("1.1.0");
}

inline QString updateManifestUrl()
{
    return QStringLiteral("https://get.psmgr.pp.ua/version.json");
}

} // namespace AppVersion
