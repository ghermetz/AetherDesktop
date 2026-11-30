#include <QtQuickTest/quicktest.h>
#include <QQmlEngine>
#include <QStandardPaths>

class Setup : public QObject
{
    Q_OBJECT
public:
    Setup()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

public Q_SLOTS:
    void qmlEngineAvailable(QQmlEngine *engine)
    {
        engine->addImportPath(QStringLiteral(AETHER_QML_IMPORT_DIR));
    }
};

QUICK_TEST_MAIN_WITH_SETUP(tst_design_system, Setup)

#include "tst_design_system.moc"
