#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "filexorconvertion.h"

#include <QMainWindow>
#include <QStateMachine>
#include <QMetaEnum>
#include <QFutureWatcher>
#include <QString>
#include <QStringList>
#include <QTimer>
//#include <QMap>
//#include <QScopedPointer>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

signals:
    void passFinished();
    void singlePassRequest();

private slots:
    void browseInputDir();
    void browseOutputDir();
    void cacheConfiguration();
    void prepareForPass();
    void convertNextFile();
    void commitFileConvertionFinnished();
    //void cancelPass();
    //void commitConvertionResult(bool isSuccess, QString inputFilePath);

private:
    using OperandType = quint64;
    static_assert(std::is_integral_v<OperandType>);


    enum OutputPolicy{
        Overwrite,
        Numbering
    };
    Q_ENUM(OutputPolicy)

    enum DeleteInputFileCondition{
        NoDelete = 0,
        OnSuccess = 1,
        Always = 2
    };
    Q_ENUM(DeleteInputFileCondition)

    const std::array<QString, 2> outputPolicyUIText = {
        "overwrite",
        "numbering"
    };

    const std::array<QString, 3> deleteInputFileUIText = {
        "do not delete input files",
        "delete only succesfuly converted input files",
        "always delete input files"
    };

    void setupUI();

    QStateMachine fileProcessingSM;
    struct{
        QState
            await,
            //awaitForAutoPasses,
            singlePass,
            configuring,
            autoPass,
            awaitForTimer,
            cancelling;
    }states;

    //FileGroupConverter converter;
    QFutureWatcher<bool> convertionWatcher;
    QTimer autoConvertionTimer;

    struct ConvertConfiguration{
        QString inputDir;
        QStringList inputFilePatterns;
        QString outputDir;
        OperandType operand;
        FileXorConverting::DeleteFileCondition deleteInputFileCondition;
        FileXorConverting::FilesCollisionResolutionMode outputMode;
    }convertConfig;

    qsizetype passFileCount = 0;
    qsizetype convertedFilesCount = 0;
    QStringList condidatInputFileNames;

    Ui::MainWindow *ui;
};
#endif // MAINWINDOW_H
