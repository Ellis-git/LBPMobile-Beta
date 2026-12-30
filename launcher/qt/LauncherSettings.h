#pragma once

#include <QElapsedTimer>
#include <QMap>
#include <QObject>
#include "CrashDiagnostics.h"
#include "ShaderListManager.h"
#include "VoiceAudio.h"
#include <QStringList>
#include <QVariant>
#include <QUrl>

class QTimer;

class LauncherSettings : public QObject {
    Q_OBJECT
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(QString gameTitle READ gameTitle NOTIFY changed)
    Q_PROPERTY(QUrl banner READ banner NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)
    Q_PROPERTY(QString architecture READ architecture CONSTANT)
    Q_PROPERTY(QVariantList actions READ actions CONSTANT)
    Q_PROPERTY(QStringList saveNames READ saveNames NOTIFY changed)
    Q_PROPERTY(QStringList keyboardOptions READ keyboardOptions CONSTANT)
    Q_PROPERTY(QStringList controllerOptions READ controllerOptions CONSTANT)
    Q_PROPERTY(double gyroPitch READ gyroPitch NOTIFY gyroChanged)
    Q_PROPERTY(double gyroRoll READ gyroRoll NOTIFY gyroChanged)
    Q_PROPERTY(bool gyroAvailable READ gyroAvailable NOTIFY gyroChanged)
    Q_PROPERTY(QString accountUser READ accountUser NOTIFY accountChanged)
    Q_PROPERTY(QString accountState READ accountState NOTIFY accountChanged)
    /* The friends list (runtime_friends.cpp): the shadNet list the Windows FriendsPanel draws.
       friendList is one {name, section, online} map per entry; friendsState is idle, busy, ready
       or error; friendsStatus is the line under the name field. */
    Q_PROPERTY(QVariantList friendList READ friendList NOTIFY friendsChanged)
    Q_PROPERTY(QString friendsState READ friendsState NOTIFY friendsChanged)
    Q_PROPERTY(QString friendsStatus READ friendsStatus NOTIFY friendsChanged)
public:
    explicit LauncherSettings(QObject *parent = nullptr, const QString &basePath = {});
    ~LauncherSettings() override;
    int revision() const { return m_revision; }
    QString status() const;
    QString gameTitle() const;
    QUrl banner() const;
    QString message() const { return m_message; }
    QString architecture() const;
    QVariantList actions() const;
    QStringList saveNames() const;
    QStringList keyboardOptions() const;
    QStringList controllerOptions() const;
    double gyroPitch() const { return m_gyroPitch; }
    double gyroRoll() const { return m_gyroRoll; }
    bool gyroAvailable() const { return m_gyroAvailable; }

    Q_INVOKABLE QVariant value(const QString &key) const;
    Q_INVOKABLE void setValue(const QString &key, const QVariant &value);
    Q_INVOKABLE bool save();
    Q_INVOKABLE void applyAndroidPerformancePreset();
    Q_INVOKABLE void play();
    Q_INVOKABLE void chooseFolder(const QString &key);
    Q_INVOKABLE void setFolder(const QString &key, const QUrl &url);
    Q_INVOKABLE void storageSettings();
    Q_INVOKABLE void openLink(const QUrl &url);
    Q_INVOKABLE QString binding(const QString &key, bool controller) const;
    Q_INVOKABLE bool setBinding(const QString &key, bool controller, const QString &values);
    Q_INVOKABLE void resetBindings();
    Q_INVOKABLE QString readLog() const;
    Q_INVOKABLE void shareReport();
    Q_INVOKABLE bool saveTrophyKey(const QString &key);
    Q_INVOKABLE QString trophyKey() const;
    Q_INVOKABLE void clearShaderCache();
    Q_INVOKABLE bool createSave(const QString &name);
    Q_INVOKABLE bool renameSave(const QString &name);
    Q_INVOKABLE bool archiveSave();
    Q_INVOKABLE void notify(const QString &message);
    Q_INVOKABLE void startGyroTest();
    Q_INVOKABLE void stopGyroTest();
    /* The lbppc.com sign-in (runtime_signin.c): signIn() opens the browser for the OAuth flow,
       accountUser/accountState are what the Online panel shows, signOut() forgets the session. */
    Q_INVOKABLE void signIn();
    Q_INVOKABLE void signOut();
    QString accountUser() const;
    QString accountState() const;
    /* The friends tab (runtime_friends.cpp): showFriends() opens the list (first time starts the
       refresh), addFriend() sends a request or accepts one, removeFriend() removes a friend,
       declines a request to answer or cancels one sent. */
    Q_INVOKABLE void showFriends();
    Q_INVOKABLE void addFriend(const QString &name);
    Q_INVOKABLE void removeFriend(const QString &name);
    QVariantList friendList() const { return m_friendsCache; }
    QString friendsState() const;
    QString friendsStatus() const;
    void folderPicked(int target, const QString &path);

signals:
    void changed();
    void gyroChanged();
    void accountChanged();
    void friendsChanged();

private:
    void pollGyro();
    void pollSignIn();
    void pollFriends();
    void tickFriends();
    void refreshFriends();
    void configureFriends();
    bool friendAccount(QString *server, QString *name, QString *password) const;
    void load();
    void loadBindings();
    void defaultBindings();
    bool saveBindings();
    bool writeLaunchFiles();
    void touch();
    QString m_base;
    QString m_message;
    int m_revision = 0;
    QMap<QString, QVariant> m_values;
    QMap<QString, QStringList> m_keys, m_pads;
    QStringList m_otherInput;
    bool m_bindingsLoaded = false;
    bool m_bindingsDirty = false;
    double m_gyroPitch = 0.0, m_gyroRoll = 0.0;
    bool m_gyroAvailable = false, m_gyroRunning = false;
    QTimer *m_signinPoll = nullptr;
    QString m_signinSeen;
    int m_signinSeenState = -1;
    QTimer *m_friendsPoll = nullptr;
    QTimer *m_friendsTick = nullptr;
    bool m_friendsSeen = false;     /* the tab was opened: only then does the list refresh */
    bool m_friendsHold = false;     /* Play started the game: shadNet has one sign-in per account */
    QElapsedTimer m_friendsHoldSince;
    int m_friendsSeenState = -1;
    QString m_friendsSeenStatus;
    unsigned m_friendsCacheVersion = 0;
    QVariantList m_friendsCache;
    QString m_friendsAccount;       /* what the core was last configured with */
};
