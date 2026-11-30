#pragma once

#include <QByteArray>
#include <QString>

// Thin wrapper around Windows Hello KeyCredentialManager (WinRT).
// All calls are synchronous; call them from a worker thread because the
// Windows Hello prompt can block for a while.
namespace WinHello {

bool available();
bool isSupported(QString *error = nullptr);

// Creates (or replaces) the application key credential.
bool createCredential(const QString &name, QString *error = nullptr);

// Requests a Windows Hello signature for `data`. The user sees the real
// Windows Hello / PIN prompt. The signature is deterministic for a fixed
// input, so it can be used to derive a local encryption key.
bool sign(const QString &name, const QByteArray &data,
          QByteArray *signature, QString *error = nullptr);

} // namespace WinHello
