#include "CalculatorGUI.h"

#include <QColor>
#include <QFont>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMessageBox>
#include <QPalette>
#include <QPushButton>
#include <QVBoxLayout>

CalculatorGUI::CalculatorGUI(QWidget* parent)
    : QWidget(parent), engine_(), keyboard_(engine_) {
    setWindowTitle(QStringLiteral("Calculator"));
    setFocusPolicy(Qt::StrongFocus);

    QPalette pal = palette();
    pal.setColor(QPalette::Window, QColor(230, 230, 230));
    setPalette(pal);
    setAutoFillBackground(true);

    buildUi();
    refresh();
    resize(340, 520);
    setMinimumSize(300, 460);
    setFocus();
}

QPushButton* CalculatorGUI::createButton(const QString& text, const char* role,
                                         const std::function<void()>& action) {
    QPushButton* button = new QPushButton(text, this);
    button->setProperty("role", QString::fromLatin1(role));
    button->setFocusPolicy(Qt::NoFocus);
    button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    button->setMinimumHeight(46);
    connect(button, &QPushButton::clicked, this, [this, action]() {
        action();
        refresh();
    });
    return button;
}

void CalculatorGUI::buildUi() {
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(6, 6, 6, 6);
    mainLayout->setSpacing(4);

    QLabel* titleLabel = new QLabel(QStringLiteral("Standard"), this);
    titleLabel->setObjectName(QStringLiteral("title"));
    mainLayout->addWidget(titleLabel);

    // expression line
    expressionLabel_ = new QLabel(this);
    expressionLabel_->setObjectName(QStringLiteral("expression"));
    expressionLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    expressionLabel_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    expressionLabel_->setMinimumHeight(24);
    mainLayout->addWidget(expressionLabel_);

    // result display
    displayLabel_ = new QLabel(this);
    displayLabel_->setObjectName(QStringLiteral("display"));
    displayLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    displayLabel_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    displayLabel_->setMinimumHeight(64);
    QFont displayFont = displayLabel_->font();
    displayFont.setPointSize(30);
    displayFont.setBold(true);
    displayLabel_->setFont(displayFont);
    mainLayout->addWidget(displayLabel_);

    // memory row
    QHBoxLayout* memoryLayout = new QHBoxLayout();
    memoryLayout->setSpacing(2);
    memoryClearButton_ = createButton(QStringLiteral("MC"), "memory", [this]() { engine_.memoryClear(); });
    memoryRecallButton_ = createButton(QStringLiteral("MR"), "memory", [this]() { engine_.memoryRecall(); });
    QPushButton* memoryAddButton = createButton(QStringLiteral("M+"), "memory", [this]() { engine_.memoryAdd(); });
    QPushButton* memorySubButton = createButton(QStringLiteral("M-"), "memory", [this]() { engine_.memorySubtract(); });
    QPushButton* memoryStoreButton = createButton(QStringLiteral("MS"), "memory", [this]() { engine_.memoryStore(); });
    memoryListButton_ = createButton(QStringLiteral("M\u25BE"), "memory", [this]() { showMemory(); });
    const QList<QPushButton*> memoryButtons = {memoryClearButton_, memoryRecallButton_, memoryAddButton,
                                               memorySubButton, memoryStoreButton, memoryListButton_};
    for (QPushButton* button : memoryButtons) {
        button->setMinimumHeight(30);
        memoryLayout->addWidget(button);
    }
    mainLayout->addLayout(memoryLayout);

    // 6 x 4 button grid
    QGridLayout* grid = new QGridLayout();
    grid->setSpacing(2);
    for (int row = 0; row < 6; ++row) {
        grid->setRowStretch(row, 1);
    }
    for (int col = 0; col < 4; ++col) {
        grid->setColumnStretch(col, 1);
    }

    auto add = [this, grid](int row, int col, const QString& text, const char* role,
                            const std::function<void()>& action) {
        grid->addWidget(createButton(text, role, action), row, col);
    };

    // row 1:  %  CE  C  backspace
    add(0, 0, QStringLiteral("%"), "op", [this]() { engine_.percent(); });
    add(0, 1, QStringLiteral("CE"), "op", [this]() { engine_.clearEntry(); });
    add(0, 2, QStringLiteral("C"), "op", [this]() { engine_.clearAll(); });
    add(0, 3, QStringLiteral("\u232B"), "op", [this]() { engine_.backspace(); });

    // row 2:  1/x  x^2  sqrt  divide
    add(1, 0, QStringLiteral("1/x"), "op", [this]() { engine_.reciprocal(); });
    add(1, 1, QStringLiteral("x\u00B2"), "op", [this]() { engine_.square(); });
    add(1, 2, QStringLiteral("\u221A") + QStringLiteral("x"), "op", [this]() { engine_.squareRoot(); });
    add(1, 3, QStringLiteral("\u00F7"), "op", [this]() { engine_.setOperator(BinaryType::Divide); });

    // rows 3-5: digits and operators
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            const int digit = 7 - row * 3 + col;
            add(2 + row, col, QString::number(digit), "digit", [this, digit]() { engine_.inputDigit(digit); });
        }
    }
    add(2, 3, QStringLiteral("\u00D7"), "op", [this]() { engine_.setOperator(BinaryType::Multiply); });
    add(3, 3, QStringLiteral("\u2212"), "op", [this]() { engine_.setOperator(BinaryType::Subtract); });
    add(4, 3, QStringLiteral("+"), "op", [this]() { engine_.setOperator(BinaryType::Add); });

    // row 6:  +/-  0  .  =
    add(5, 0, QStringLiteral("+/\u2212"), "digit", [this]() { engine_.negate(); });
    add(5, 1, QStringLiteral("0"), "digit", [this]() { engine_.inputDigit(0); });
    add(5, 2, QStringLiteral("."), "digit", [this]() { engine_.inputDecimal(); });
    add(5, 3, QStringLiteral("="), "equals", [this]() { engine_.equals(); });

    mainLayout->addLayout(grid, 1);

    setStyleSheet(QStringLiteral(
        "QLabel#title { font-weight: bold; font-size: 15px; }"
        "QLabel#expression { color: #606060; font-size: 14px; }"
        "QLabel#display { color: #000000; }"
        "QPushButton { border: 1px solid #D0D0D0; font-size: 18px; }"
        "QPushButton[role=\"digit\"] { background-color: #FAFAFA; font-weight: bold; }"
        "QPushButton[role=\"digit\"]:hover { background-color: #EDEDED; }"
        "QPushButton[role=\"digit\"]:pressed { background-color: #D8D8D8; }"
        "QPushButton[role=\"op\"] { background-color: #F0F0F0; }"
        "QPushButton[role=\"op\"]:hover { background-color: #E2E2E2; }"
        "QPushButton[role=\"op\"]:pressed { background-color: #D0D0D0; }"
        "QPushButton[role=\"equals\"] { background-color: #0078D7; color: white; font-size: 22px; }"
        "QPushButton[role=\"equals\"]:hover { background-color: #1A86DB; }"
        "QPushButton[role=\"equals\"]:pressed { background-color: #006CC1; }"
        "QPushButton[role=\"memory\"] { background-color: transparent; border: none; font-size: 13px; }"
        "QPushButton[role=\"memory\"]:hover { background-color: #D6D6D6; }"
        "QPushButton[role=\"memory\"]:disabled { color: #A0A0A0; }"));
}

void CalculatorGUI::refresh() {
    expressionLabel_->setText(QString::fromUtf8(engine_.expressionText().c_str()));

    const QString text = QString::fromUtf8(engine_.displayText().c_str());
    displayLabel_->setText(text);

    // shrink the font when the text gets long
    const int length = static_cast<int>(text.size());
    int size = 30;
    if (length > 11) {
        size = qMax(12, 30 - (length - 11));
    }
    QFont font = displayLabel_->font();
    font.setPointSize(size);
    displayLabel_->setFont(font);

    const bool memory = engine_.hasMemory();
    memoryClearButton_->setEnabled(memory);
    memoryRecallButton_->setEnabled(memory);
    memoryListButton_->setEnabled(memory);
}

void CalculatorGUI::showMemory() {
    QMessageBox::information(this, QStringLiteral("Memory"),
                             QStringLiteral("Stored value: ") +
                                 QString::fromUtf8(engine_.memoryText().c_str()));
}

void CalculatorGUI::keyPressEvent(QKeyEvent* event) {
    if (keyboard_.handleKey(event->key(), event->text())) {
        refresh();
        event->accept();
    } else {
        QWidget::keyPressEvent(event);
    }
}
