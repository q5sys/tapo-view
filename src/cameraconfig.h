#ifndef CAMERACONFIG_H
#define CAMERACONFIG_H

#include <QString>

struct CameraConfig {
    QString name;
    QString url;
    QString username;
    QString password;
    QString savePath;
    
    bool isValid() const {
        return !url.isEmpty() && !username.isEmpty() && !password.isEmpty() && !savePath.isEmpty();
    }
    
    static QString urlEncode(const QString &str) {
        QString encoded;
        for (const QChar &c : str) {
            if (c.isLetterOrNumber() || c == '-' || c == '_' || c == '.' || c == '~') {
                encoded += c;
            } else {
                encoded += QStringLiteral("%") + QString::number(c.toLatin1(), 16).toUpper().rightJustified(2, '0');
            }
        }
        return encoded;
    }
    
    QString getAuthenticatedUrl() const {
        if (url.isEmpty() || username.isEmpty() || password.isEmpty()) {
            return url;
        }
        
        QString authUrl = url;
        if (authUrl.startsWith("rtsp://")) {
            authUrl.insert(7, urlEncode(username) + ":" + urlEncode(password) + "@");
        }
        return authUrl;
    }
};

#endif // CAMERACONFIG_H
