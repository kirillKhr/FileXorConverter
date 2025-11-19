#ifndef XOROPERANDLINEEDIT_H
#define XOROPERANDLINEEDIT_H

#include <QLineEdit>
#include <QRegularExpressionValidator>

template<typename T>
class XorOperandLineEdit: public QLineEdit
{
public:
    using OperandType = T;

    static_assert(std::is_integral_v<OperandType>);
    static_assert(sizeof(OperandType) <= sizeof(qulonglong));

private:
    const qsizetype HEX_CHAR_COUNT = sizeof(OperandType)*2;
    const OperandType DEFAULT_OPERAND_VALUE = 0;

    QRegularExpressionValidator hexOpValidator;

public:
    XorOperandLineEdit(QWidget *parent = nullptr):
        QLineEdit(parent),
        hexOpValidator(
            QRegularExpression(
                QString("[\\dA-Fa-f]{0,%1}").arg(HEX_CHAR_COUNT)
            )
        )
    {
        setValidator(&hexOpValidator);
        setSize();
        setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        setPlaceholderText("0");
    }

    OperandType getOperandValue(){
        QString operandValueStr = text();
        if(operandValueStr.isEmpty())
            return DEFAULT_OPERAND_VALUE;

        bool isSuccess;
        OperandType operandValue = operandValueStr.toULongLong(&isSuccess, 16);
        if(!isSuccess){
            assert(false);
            qCritical("failed to convert ui input to integral operand value");
            return DEFAULT_OPERAND_VALUE;
        }

        return operandValue;
    }


private:

    void setSize(){
        QSize lastSize = size();

        QFontMetrics fm = fontMetrics();
        int width = fm.averageCharWidth() * HEX_CHAR_COUNT;
        width += contentsMargins().right() + contentsMargins().left();
        width += textMargins().right() + textMargins().left();
        width += 22;

        lastSize.setWidth(width);

        setFixedSize(lastSize);
    }

};

#endif // XOROPERANDLINEEDIT_H
