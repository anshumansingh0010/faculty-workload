#include "Security.h"

#include <QCryptographicHash>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <openssl/crypto.h>
#include <openssl/evp.h>

namespace {
QByteArray randomBytes(int count) {
    QByteArray buf(count, '\0');
    auto *rng = QRandomGenerator::system();
    for (int i = 0; i < count; ++i) {
        buf[i] = static_cast<char>(rng->bounded(256));
    }
    return buf;
}

QByteArray pbkdf2Sha256(const QString &password, const QByteArray &salt, int iterations) {
    const QByteArray pwdBytes = password.toUtf8();
    QByteArray out(32, '\0');
    const int ok = PKCS5_PBKDF2_HMAC(
        pwdBytes.constData(), pwdBytes.size(),
        reinterpret_cast<const unsigned char *>(salt.constData()), salt.size(),
        iterations,
        EVP_sha256(),
        out.size(),
        reinterpret_cast<unsigned char *>(out.data())
    );
    return (ok == 1) ? out : QByteArray();
}
} // namespace

QString Security::hashPassword(const QString &password, int iterations) {
    const QByteArray salt = randomBytes(16);
    const QByteArray derived = pbkdf2Sha256(password, salt, iterations);
    return QString("pbkdf2_sha256$%1$%2$%3")
        .arg(iterations)
        .arg(QString::fromLatin1(salt.toHex()), QString::fromLatin1(derived.toHex()));
}

bool Security::verifyPassword(const QString &password,
                              const QString &storedHash,
                              const QString &legacySalt,
                              bool &needsRehash) {
    needsRehash = false;

    if (storedHash.startsWith("pbkdf2_sha256$")) {
        const QStringList parts = storedHash.split('$');
        if (parts.size() != 4) return false;

        bool ok = false;
        const int iterations = parts[1].toInt(&ok);
        if (!ok || iterations <= 0) return false;

        const QByteArray salt = QByteArray::fromHex(parts[2].toLatin1());
        const QByteArray expected = QByteArray::fromHex(parts[3].toLatin1());
        if (salt.isEmpty() || expected.isEmpty()) return false;

        const QByteArray actual = pbkdf2Sha256(password, salt, iterations);
        if (actual.size() != expected.size()) return false;

        const bool match = (CRYPTO_memcmp(actual.constData(), expected.constData(),
                                          static_cast<size_t>(expected.size())) == 0);
        if (match && iterations < kDefaultIterations) {
            needsRehash = true;
        }
        return match;
    }

    // Legacy v3 SHA-256(salt + password)
    const QByteArray combined = (legacySalt + password).toUtf8();
    const QByteArray legacyComputed = QCryptographicHash::hash(combined, QCryptographicHash::Sha256).toHex();
    const QByteArray legacyStored = storedHash.toLatin1();
    if (legacyComputed.size() != legacyStored.size()) return false;

    const bool match = (CRYPTO_memcmp(legacyComputed.constData(), legacyStored.constData(),
                                      static_cast<size_t>(legacyStored.size())) == 0);
    if (match) {
        needsRehash = true;
    }
    return match;
}

bool Security::validatePasswordPolicy(const QString &password, QString &errorMsg) {
    if (password.length() < 8) {
        errorMsg = "Password must be at least 8 characters long.";
        return false;
    }
    const bool hasLetter = password.contains(QRegularExpression("[A-Za-z]"));
    const bool hasDigitOrSymbol = password.contains(QRegularExpression("[0-9\\W_]"));
    if (!hasLetter || !hasDigitOrSymbol) {
        errorMsg = "Password must contain at least one letter and one number or symbol.";
        return false;
    }
    return true;
}
