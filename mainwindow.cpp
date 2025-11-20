#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "filexorconvertion.h"

#include <qfiledialog>
#include <qlogging.h>
#include <QDir>
#include <QtConcurrent>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    ui(new Ui::MainWindow)
{
    setupUI();

    autoConvertionTimer.setSingleShot(true);

    connect(&convertionWatcher, SIGNAL(finished()), this, SLOT(commitFileConvertionFinished()));
    connect(this, SIGNAL(passFinished()), this, SLOT(commitFileConvertionPassFinished()));

    connect(&states.await, SIGNAL(entered()), &autoConvertionTimer, SLOT(stop()));

    states.await.assignProperty(ui->settingsContainer, "enabled", true);
    states.await.assignProperty(ui->singlePassButton, "enabled", true);
    states.await.assignProperty(ui->autoPassesButton, "enabled", true);
    states.await.assignProperty(ui->cancelButton, "enabled", false);
    states.await.assignProperty(ui->repeatPeriodEdit, "enabled", true);
    connect(&states.await, SIGNAL(entered()), ui->timeRemainsBeforeAutoPassLabel, SLOT(deactivate()));
    states.await.assignProperty(ui->timeRemainsDescLabel, "visible", false);

    states.await.addTransition(ui->singlePassButton, SIGNAL(clicked(bool)), &states.singlePass);
    states.await.addTransition(ui->autoPassesButton, SIGNAL(clicked(bool)), &states.configuring);


    states.singlePass.assignProperty(ui->singlePassButton, "enabled", false);
    states.singlePass.assignProperty(ui->autoPassesButton, "enabled", false);
    states.singlePass.assignProperty(ui->cancelButton, "enabled", true);
    connect(&states.singlePass, SIGNAL(entered()), this, SLOT(cacheConfiguration()));
    connect(&states.singlePass, SIGNAL(entered()), this, SLOT(prepareForPass()));
    connect(&states.singlePass, SIGNAL(entered()), this, SLOT(convertNextFile()));
    states.singlePass.addTransition(this, SIGNAL(passFinished()), &states.await);
    states.singlePass.addTransition(ui->cancelButton, SIGNAL(clicked(bool)), &states.cancelling);


    states.configuring.assignProperty(ui->settingsContainer, "enabled", false);
    states.configuring.assignProperty(ui->singlePassButton, "enabled", false);
    states.configuring.assignProperty(ui->autoPassesButton, "enabled", false);
    states.configuring.assignProperty(ui->repeatPeriodEdit, "enabled", false);
    connect(&states.configuring, QState::entered, this, [](){qDebug("configuring");});
    connect(&states.configuring, SIGNAL(entered()), this, SLOT(cacheConfiguration()), Qt::DirectConnection);
    connect(&states.configuring, QState::entered, this, [this](){
        int ms = QTime(0,0,0).msecsTo(ui->repeatPeriodEdit->time());
        assert(ms >= 0);

        qDebug()<< "time interval:" <<ms<< "msec";
        autoConvertionTimer.setInterval(ms);
    });
    states.configuring.addTransition(&states.autoPass);

    connect(&states.autoPass, QState::entered, this, [](){qDebug("auto pass");});
    states.autoPass.assignProperty(ui->cancelButton, "enabled", true);
    connect(&states.autoPass, SIGNAL(entered()), this, SLOT(prepareForPass()));
    connect(&states.autoPass, SIGNAL(entered()), this, SLOT(convertNextFile()));
    states.autoPass.addTransition(this, SIGNAL(passFinished()), &states.awaitForTimer);
    states.autoPass.addTransition(ui->cancelButton, SIGNAL(clicked(bool)), &states.cancelling);

    connect(&states.awaitForTimer, QState::entered, this, [](){qDebug("await for timer");});
    connect(&states.awaitForTimer, SIGNAL(entered()), &autoConvertionTimer, SLOT(start()));
    connect(&states.awaitForTimer, SIGNAL(entered()), ui->timeRemainsBeforeAutoPassLabel, SLOT(activate()));
    states.awaitForTimer.assignProperty(ui->timeRemainsDescLabel, "visible", true);
    states.awaitForTimer.addTransition(&autoConvertionTimer, SIGNAL(timeout()), &states.autoPass);
    states.awaitForTimer.addTransition(ui->cancelButton, SIGNAL(clicked(bool)), &states.await);
    //states.autoPass.addTransition();

    states.cancelling.assignProperty(ui->cancelButton, "enabled", false);
    connect(&states.cancelling, QState::entered, this, [](){qDebug("cancelling");});
    connect(&states.cancelling, SIGNAL(entered()), &convertionWatcher, SLOT(cancel()));
    states.cancelling.addTransition(this, SIGNAL(passFinished()), &states.await);

    fileProcessingSM.addState(&states.await);
    fileProcessingSM.addState(&states.singlePass);
    fileProcessingSM.addState(&states.configuring);
    fileProcessingSM.addState(&states.autoPass);
    fileProcessingSM.addState(&states.awaitForTimer);
    fileProcessingSM.addState(&states.cancelling);
    fileProcessingSM.setInitialState(&states.await);
    fileProcessingSM.start();

}

void MainWindow::setupUI(){
    ui->setupUi(this);

    //directory selection
    #ifdef QT_DEBUG
    ui->inputDirPathEdit->setText(QDir::currentPath()+"/in");
    ui->outputDirPathEdit->setText(QDir::currentPath()+"/out");
    #else
    ui->inputDirPathEdit->setText(QDir::currentPath());
    ui->outputDirPathEdit->setText(QDir::currentPath());
    #endif

    connect(ui->inputDirBrowseButton, SIGNAL(clicked(bool)), this, SLOT(browseInputDir()), Qt::DirectConnection);
    connect(ui->outputDirBrowseButton, SIGNAL(clicked(bool)), this, SLOT(browseOutputDir()), Qt::DirectConnection);


    //output policy
    QMetaEnum outputPolicyMeta = QMetaEnum::fromType<OutputPolicy>();
    int policyCount = outputPolicyMeta.keyCount();
    assert(policyCount > 0);

    ui->outputPolicyComboBox->clear();
    if(policyCount > 0)
        for(int i = 0; i < policyCount; i++){
            auto value = outputPolicyMeta.value(i);
            ui->outputPolicyComboBox->addItem(outputPolicyUIText[i], value);
        }


    //delete input file condition
    QMetaEnum deleteInputFileConditionMeta = QMetaEnum::fromType<DeleteInputFileCondition>();
    int condtionCount = deleteInputFileConditionMeta.keyCount();
    assert(condtionCount > 0);

    ui->deleteInputFileConditionComboBox->clear();
    if(policyCount > 0)
        for(int i = 0; i < condtionCount; i++){
            auto value = deleteInputFileConditionMeta.value(i);
            ui->deleteInputFileConditionComboBox->addItem(deleteInputFileUIText[i], value);
        }


    //time count label
    ui->timeRemainsBeforeAutoPassLabel->setTimerForTracking(&autoConvertionTimer);

    //status bar
    ui->statusbar->addPermanentWidget(&convertionStatusLabel);
}

MainWindow::~MainWindow()
{
    convertionWatcher.cancel();
    convertionWatcher.waitForFinished();
    delete ui;
}

void MainWindow::convertNextFile(){
    if(condidatInputFileNames.isEmpty()){
        emit passFinished();
        return;
    }

    QString nextFileName = condidatInputFileNames.takeFirst();

    QFuture<bool> newConvertHndl = QtConcurrent::run(
        qOverload<
            QPromise<bool>&,
            QString, QString,
            OperandType,
            FileXorConverting::DeleteFileCondition,
            FileXorConverting::FilesCollisionResolutionMode
        >
        (FileXorConverting::convertFile<OperandType>),
        convertConfig.inputDir + "/" + nextFileName,
        convertConfig.outputDir + "/" + nextFileName,
        convertConfig.operand,
        convertConfig.deleteInputFileCondition,
        convertConfig.outputMode
    );

    convertionWatcher.setFuture(newConvertHndl);

    convertionStatusLabel.setText(
        QString("converting file(%1/%2): ").
        arg(passFileCount - condidatInputFileNames.count()).
        arg(passFileCount) +
        nextFileName
    );
}

void MainWindow::commitFileConvertionFinished(){
    if(fileProcessingSM.configuration().contains(&states.cancelling)){
        emit passFinished();
        return;
    }

    if(convertionWatcher.result())
        convertedFilesCount++;

    convertNextFile();
}

void MainWindow::commitFileConvertionPassFinished(){
    if(fileProcessingSM.configuration().contains(&states.cancelling))
        ui->statusbar->showMessage(
            tr("convertion cenceled"),
            6000
        );
    else
        ui->statusbar->showMessage(
            tr("convertion completed"),
            6000
        );

    convertionStatusLabel.setText(
        QString("last conversion: %1 out of %2 files where succesfully converted").
        arg(convertedFilesCount).
        arg(passFileCount)
    );
}

void MainWindow::prepareForPass(){

    condidatInputFileNames = QDir(convertConfig.inputDir).entryList(
        convertConfig.inputFilePatterns,
        QDir::Files|QDir::Readable
    );

    if(condidatInputFileNames.count())
        qDebug() << "found input files:" << condidatInputFileNames.join(" ");
    else{
        qDebug() << "could not find any input files";
        return;
    }

    passFileCount = condidatInputFileNames.count();
    convertedFilesCount = 0;
}

void  MainWindow::cacheConfiguration(){
    FileXorConverting::DeleteFileCondition inputDeleteCondition;
    DeleteInputFileCondition selectedDeleteCondition
        = ui->deleteInputFileConditionComboBox->currentData().value<DeleteInputFileCondition>();
    switch (selectedDeleteCondition) {
    case NoDelete:
        inputDeleteCondition = FileXorConverting::NoDelete;
        break;
    case OnSuccess:
        inputDeleteCondition = FileXorConverting::OnSuccess;
        break;
    case Always:
        inputDeleteCondition = FileXorConverting::Always;
        break;
    default:
        assert(false&&"invalid delete input files condition");
        inputDeleteCondition = FileXorConverting::NoDelete;
        break;
    }


    FileXorConverting::FilesCollisionResolutionMode outputMode;
    OutputPolicy selectedOutputPolicy = ui->outputPolicyComboBox->currentData().value<OutputPolicy>();
    switch(selectedOutputPolicy){
    case Overwrite:
        outputMode = FileXorConverting::Overwrite;
        break;
    case Numbering:
        outputMode = FileXorConverting::Numbering;
        break;
    default:
        assert(false&&"invalid output policy value");
        outputMode = FileXorConverting::Numbering;
        break;
    }

    convertConfig = ConvertConfiguration{
        QString(ui->inputDirPathEdit->text().constData()),
        ui->inputFileNamePatternEdit->text().split(" "),
        QString(ui->outputDirPathEdit->text().constData()),
        ui->operandValueLineEdit->getOperandValue(),
        inputDeleteCondition,
        outputMode
    };


}

void MainWindow::browseInputDir(){

    QString initDir = ui->inputDirPathEdit->text();

    if(!QDir(initDir).exists())
        initDir = QDir::currentPath();


    QString dirPath = QFileDialog::getExistingDirectory(this, tr("Find input directory"), initDir);


    if(!dirPath.isNull()){
        qDebug() << "specified input directory:" << dirPath;
        ui->inputDirPathEdit->setText(dirPath);
    }
}

void MainWindow::browseOutputDir(){

    QString initDir = ui->outputDirPathEdit->text();

    if(!QDir(initDir).exists())
        initDir = QDir::currentPath();

    QString dirPath = QFileDialog::getExistingDirectory(this, tr("Find output directory"), initDir);

    if(!dirPath.isNull()){
        qDebug() << "specified output directory:" << dirPath;
        ui->outputDirPathEdit->setText(dirPath);
    }
}
