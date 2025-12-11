#include <QApplication>
#include <QMessageBox>
#include "CMainWindow.h"
#include "CRawDataWidget.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    // Verify the existence and accessibility of the VSE Utilities library. This
    // has to be done only once, all further calls to ICore::instance() will succeed
    // if ICore::checkInstanceValidity() has succeeded once.
    Result res = ICore::checkInstanceValidity();
    if (!res.isOk())
    {
        QString errorText;
        if (!res.text().empty())
        {
            errorText = QString::fromStdString(res.text());
        }
        else
        {
            errorText = QString::number((uint32_t)res.code());
        }
        QMessageBox::critical(nullptr, "Severe error", QString("Access of VSE Utilities library failed (error: %1).\n\nAborting the application.").arg(errorText));
        return 1;
    }
    CMainWindow mainWindow;
    mainWindow.show();
    return app.exec();
}
