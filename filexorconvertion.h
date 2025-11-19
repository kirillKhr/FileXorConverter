#ifndef FILEXORCONVERTION_H
#define FILEXORCONVERTION_H

#include <QFile>
#include <QString>
#include <QStringList>
#include <QPromise>

namespace FileXorConverting{

    enum DeleteFileCondition{
        NoDelete = 0,
        OnSuccess = 1,
        Always = 2
    };

    enum FilesCollisionResolutionMode{
        Overwrite = 0,
        Numbering = 1
    };

    enum class FileConvertResult{
        Completed = 0,
        Canceled = 1,
        Fault = 2
    };

    template<typename OperandType>
    FileConvertResult convertFile(
        QPromise<bool> &promise,
        QFile &inputFile,
        QFile &outputFile,
        OperandType operand
    );

    template<typename OperandType>
    void convertFile(
        QPromise<bool> &promise,
        QString inputFilePath,
        QString outputFilePath,
        OperandType operand,
        DeleteFileCondition deleteInputFileCondtion = NoDelete,
        FilesCollisionResolutionMode outputMode = Overwrite
    );
}

#endif // FILEXORCONVERTION_H
