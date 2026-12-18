#include <QApplication>
#include <QLocale>
#include <QTranslator>

#include "MainWindow.h"

// Language codes with a shipped translation; anything else falls back to English.
static QString systemLanguageCode()
{
    // Prefer the environment locale (LC_ALL/LANG); fall back to the platform locale.
    QByteArray env = qgetenv("LC_ALL");
    if (env.isEmpty())
        env = qgetenv("LANG");
    QString name = QString::fromLocal8Bit(env);
    if (name.isEmpty())
        name = QLocale::system().name();
    return name.left(2);
}

static void installSystemTranslation(QApplication &app)
{
    static const QStringList supported = {
        QStringLiteral("es"), QStringLiteral("zh"), QStringLiteral("ru"),
        QStringLiteral("de"), QStringLiteral("ja"), QStringLiteral("pt"),
        QStringLiteral("fr"), QStringLiteral("pl"), QStringLiteral("it"),
        QStringLiteral("ro")};

    const QString lang = systemLanguageCode();
    if (!supported.contains(lang))
        return;

    auto *translator = new QTranslator(&app);
    if (translator->load(QStringLiteral(":/av1rec_%1.qm").arg(lang)))
        app.installTranslator(translator);
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("av1rec"));
    app.setApplicationDisplayName(QStringLiteral("AV1 Screen Recorder"));
    app.setOrganizationName(QStringLiteral("av1rec"));
    installSystemTranslation(app);

    MainWindow w;
    w.show();
    return app.exec();
}