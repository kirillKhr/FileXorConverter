#include "filexorconvertion.h"

#include <QFileInfo>
#include <qlogging.h>
#include <QDir>

namespace FileXorConverting{

    enum class BatchConvertResult{
        FullBatch = 0,
        NotFullBatch = 1,//EOF
        Fault = 2
    };

    template<typename OperandType>
    static BatchConvertResult convertBatch(
        QFile &inputFile,
        QFile &outputFile,
        OperandType operand
    ){
        assert(inputFile.openMode() & QIODevice::ReadOnly);
        assert(outputFile.openMode() & QIODevice::WriteOnly);

        const qsizetype BATCH_SIZE = 1024;
        static_assert(
            (BATCH_SIZE % sizeof(OperandType)) == 0,
            "wrong operand size"
        );

        std::array<OperandType, BATCH_SIZE/sizeof(OperandType)> inBatch;
        std::array<OperandType, BATCH_SIZE/sizeof(OperandType)> outBatch;

        int readRes = inputFile.read(reinterpret_cast<char*>(inBatch.data()), sizeof(inBatch));
        if(readRes < 0)
            return BatchConvertResult::Fault;

        qsizetype inOperandsCount = (readRes + sizeof(OperandType) - 1) / sizeof(OperandType);
        for(qsizetype i = 0; i < inOperandsCount; i++)
            outBatch[i] = inBatch[i] ^ operand;


        if(outputFile.write(reinterpret_cast<char*>(outBatch.data()), readRes) < 0)
            return BatchConvertResult::Fault;

        if(readRes != sizeof(inBatch))
            return BatchConvertResult::NotFullBatch;

        return BatchConvertResult::FullBatch;
    }

    template<typename OperandType>
    FileConvertResult convertFile(
        QPromise<bool> &promise,
        QFile &inputFile,
        QFile &outputFile,
        OperandType operand
    ){

        BatchConvertResult res;
        do{
            if(promise.isCanceled()){
                promise.addResult(false);
                return FileConvertResult::Canceled;
            }

            res = convertBatch(inputFile, outputFile, operand);
        }
        while(res == BatchConvertResult::FullBatch);


        if(res == BatchConvertResult::Fault){
            promise.addResult(false);
            return FileConvertResult::Fault;
        }


        promise.addResult(true);
        return FileConvertResult::Completed;
    }

    template<typename OperandType>
    void convertFile(
        QPromise<bool> &promise,
        QString inputFilePath,
        QString outputFilePath,
        OperandType operand,
        DeleteFileCondition deleteInputFileCondtion,
        FilesCollisionResolutionMode outputMode
    ){
        assert((deleteInputFileCondtion >= NoDelete) && (deleteInputFileCondtion <= Always));
        assert((outputMode == Overwrite) || (outputMode == Numbering));

        FileConvertResult convertResult;

        QFile iFile(inputFilePath);

        if(!iFile.open(QIODeviceBase::ExistingOnly | QIODeviceBase::ReadOnly)){
            qCritical().nospace()
                << "could not open input file("
                << inputFilePath
                << ") for reading";
            goto error;
        }

        if(outputMode == Overwrite){
            QFile oFile(outputFilePath);
            if(!oFile.open(QIODeviceBase::WriteOnly | QIODevice::Truncate)){
                qCritical().nospace()
                << "could not open output file("
                << outputFilePath
                << ") for writing";
                goto error;
            }

            convertResult = convertFile(promise, iFile, oFile, operand);
            goto dispatchConvertResult;
        }


        {
            QFileInfo oFilePathInfo(outputFilePath);
            QString
                oDirPath = oFilePathInfo.absolutePath(),
                oFileNameBase = oFilePathInfo.baseName(),
                oFileSuffix = oFilePathInfo.completeSuffix();

            qDebug()<<"dir:" << oDirPath << "base:" << oFileNameBase << "suffix:" << oFileSuffix;
            for(qsizetype i = 1; i < std::numeric_limits<qsizetype>::max(); i++){

                QString newName = QString("%1/%2(%3).%4").arg(oDirPath).arg(oFileNameBase).arg(i).arg(oFileSuffix);
                QFile oFile(newName);

                if(oFile.open(QIODeviceBase::WriteOnly | QIODeviceBase::NewOnly)){
                    qDebug() << "created file:" << newName;

                    convertResult = convertFile(promise, iFile, oFile, operand);
                    goto dispatchConvertResult;
                }
            }
            qCritical().nospace()
                << "could not create new output file"
                << "for input file("
                << inputFilePath
                << ")";
            goto error;
        }


        dispatchConvertResult:
        switch(convertResult){
            case FileConvertResult::Completed:
                qDebug()
                    << "file("
                    << inputFilePath
                    << ") successfully converted";

                if((deleteInputFileCondtion != NoDelete) && !iFile.remove())
                    qCritical().nospace()
                        << "could not delete input file("
                        << inputFilePath
                        << ") on successful convertion";
                return;

            case FileConvertResult::Fault:
                qCritical().nospace()
                    << "file("
                    << inputFilePath
                    << ") convertion failuer";

                goto delInFileOnIncomplete;

            case FileConvertResult::Canceled:
                qCritical().nospace()
                    << "file("
                    << inputFilePath
                    << ") convertion canceled";

                goto delInFileOnIncomplete;
        }



        error:
        promise.addResult(false);

        delInFileOnIncomplete:
        if((deleteInputFileCondtion == Always) && !iFile.remove())
            qCritical().nospace()
                << "could not delete input file("
                << inputFilePath
                << ") on error";
    }



    template void convertFile<quint64>(
        QPromise<bool> &promise,
        QString inputFilePath,
        QString outputFilePath,
        quint64 operand,
        DeleteFileCondition deleteInputFileCondtion,
        FilesCollisionResolutionMode outputMode
    );

}
/*
template void convertFileGroup<quint64>(
    QPromise<bool> &promise,
    QString inputDir,
    QStringList inputFilesPatterns,
    QString outputDir,
    quint64 operand,
    DeleteFileCondition deleteInputFileCondtion,
    FileCollisionResolutionMode outputMode
);*/
