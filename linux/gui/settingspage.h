#pragma once
#include "messages.h"

// Preserve native checkbox focus, keyboard handling and accessibility.
class SettingSwitch final : public QCheckBox {
  public:
    using QCheckBox::QCheckBox;
    void paintEvent(QPaintEvent *) override {
        QStyleOptionButton option;
        initStyleOption(&option);
        QPainter painter(this);
        option.rect = style()->subElementRect(QStyle::SE_CheckBoxContents, &option, this);
        style()->drawControl(QStyle::CE_CheckBoxLabel, &option, &painter, this);
        option.rect = rect();
        painter.setRenderHint(QPainter::Antialiasing);
        const auto bounds = style()->subElementRect(QStyle::SE_CheckBoxIndicator, &option, this);
        painter.setPen(hasFocus() ? QPen(palette().highlight().color(), 2) : QPen(Qt::NoPen));
        painter.setBrush(isChecked() ? QColor("#3468d9") : QColor("#838c9c"));
        painter.drawRoundedRect(bounds, 10, 10);
        painter.setPen(Qt::NoPen);
        painter.setBrush(Qt::white);
        painter.drawEllipse(bounds.left() + (isChecked() ? 18 : 3), bounds.top() + 3, 14, 14);
    }
};

// One scroll surface. Each rail button points at a section on that surface.
class SettingsPage final : public QWidget {
    QScrollArea *scroll = new QScrollArea;
    QWidget *body = new QWidget;
    QVBoxLayout *content = new QVBoxLayout(body);
    QVBoxLayout *rail = new QVBoxLayout;
    QList<QWidget *> sections;
    QList<QToolButton *> links;

    static QIcon symbol(int index, QColor color) {
        QPixmap pix(48, 48);
        pix.fill(Qt::transparent);
        QPainter p(&pix);
        p.scale(2, 2);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(color, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        switch (index) {
        case 0:
            p.drawRoundedRect(QRectF(9, 2, 6, 13), 3, 3);
            p.drawArc(QRectF(5, 5, 14, 14), 180 * 16, 180 * 16);
            p.drawLine(12, 19, 12, 22);
            break;
        case 1:
            p.drawRoundedRect(QRectF(2, 5, 20, 14), 3, 3);
            for (int y : {9, 12})
                for (int x : {6, 10, 14, 18})
                    p.drawPoint(x, y);
            p.drawLine(8, 15, 16, 15);
            break;
        case 2:
            p.drawPolyline(QPolygon({{12, 2}, {20, 5}, {20, 13}, {18, 18}, {12, 22},
                                     {6, 18}, {4, 13}, {4, 5}, {12, 2}}));
            p.drawPolyline(QPolygon({{9, 12}, {11, 14}, {15, 10}}));
            break;
        default:
            for (int x = 4; x <= 20; x += 4) {
                int h = x == 12 ? 9 : x == 8 ? 5 : x == 16 ? 6 : 2;
                p.drawLine(x, 12 - h, x, 12 + h);
            }
        }
        p.end();
        return QIcon(pix);
    }
    void highlight() {
        auto bar = scroll->verticalScrollBar();
        int selected = 0;
        for (int i = 1; i < sections.size(); ++i)
            if (sections[i]->y() <= bar->value() + 32 ||
                (bar->maximum() && bar->value() == bar->maximum()))
                selected = i;
        for (int i = 0; i < links.size(); ++i)
            links[i]->setChecked(i == selected);
    }

  public:
    QHBoxLayout *footer = new QHBoxLayout;
    SettingsPage() {
        auto outer = new QHBoxLayout(this);
        outer->setContentsMargins(0, 0, 0, 0);
        outer->setSpacing(0);
        auto side = new QWidget;
        side->setObjectName("rail");
        side->setLayout(rail);
        rail->setContentsMargins(12, 14, 12, 14);
        rail->setSpacing(10);
        auto logo = new QLabel;
        logo->setPixmap(QIcon(":/icon.png").pixmap(52, 52));
        logo->setAlignment(Qt::AlignCenter);
        rail->addWidget(logo);
        rail->addSpacing(12);
        rail->addStretch();
        outer->addWidget(side);
        auto right = new QVBoxLayout;
        outer->addLayout(right, 1);
        right->setSpacing(0);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setWidgetResizable(true);
        scroll->setWidget(body);
        content->setContentsMargins(24, 22, 24, 24);
        content->setSpacing(18);
        auto heading = label(message("gui.settings"));
        heading->setObjectName("heading");
        content->addWidget(heading);
        right->addWidget(scroll);
        footer->setContentsMargins(24, 12, 24, 12);
        right->addLayout(footer);
        connect(scroll->verticalScrollBar(), &QScrollBar::valueChanged, this,
                [this] { highlight(); });
    }
    QFormLayout *section(QString key) {
        const auto text = message(key);
        auto card = new QFrame;
        card->setObjectName("card");
        sections << card;
        auto form = new QFormLayout(card);
        form->setContentsMargins(20, 17, 20, 19);
        form->setHorizontalSpacing(20);
        form->setVerticalSpacing(12);
        form->setRowWrapPolicy(QFormLayout::WrapLongRows);
        form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        auto title = label(text);
        title->setObjectName("section");
        form->addRow(title);
        content->addWidget(card);
        auto button = new QToolButton;
        button->setToolTip(text);
        button->setAccessibleName(text);
        button->setCheckable(true);
        button->setFixedSize(52, 46);
        button->setIconSize(QSize(24, 24));
        links << button;
        rail->insertWidget(rail->count() - 1, button);
        connect(button, &QToolButton::clicked, this, [this, card] {
            scroll->verticalScrollBar()->setValue(card == sections.first() ? 0 : card->y() - 16);
            highlight();
        });
        return form;
    }
    void theme(const QPalette &colors) {
        const bool dark = colors.window().color().lightness() < 128;
        for (int i = 0; i < links.size(); ++i)
            links[i]->setIcon(symbol(i, dark ? "#e5e9f2" : "#334158"));
        setStyleSheet(QString(R"(
            #rail, #card { background: %1; }
            #card { border-radius: 18px; border: 1px solid %2; }
            QScrollArea > QWidget > QWidget { background: %3; }
            #heading { font-size: 24px; font-weight: 700; }
            #section { font-size: 17px; font-weight: 600; padding-bottom: 3px; }
            QToolButton { border: none; border-radius: 14px; }
            QToolButton:hover, QPushButton:hover { background: %2; }
            QToolButton:checked { background: %4; }
            QPushButton, QLineEdit, QComboBox, QSpinBox {
                border: 1px solid %2; border-radius: 9px; padding: 6px 10px;
                background: %3; min-height: 20px;
            }
            QCheckBox { spacing: 10px; min-height: 26px; }
            QCheckBox::indicator { width: 35px; height: 20px; }
            QScrollBar:vertical { width: 10px; background: %3; }
            QScrollBar::handle:vertical { background: #858fa1; border-radius: 4px; min-height: 28px; }
            QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
            QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
            QPushButton#save { background: #315fc5; color: white; padding: 7px 22px; }
            QPushButton#save:hover { background: #244baf; }
            QPushButton#save:disabled { background: #737c8e; }
            QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QPushButton:focus,
            QToolButton:focus { border: 1px solid #6392ed; }
        )").arg(dark ? "#282a30" : "#ffffff", dark ? "#424650" : "#dde2ea",
                dark ? "#1b1d22" : "#f3f5f9", dark ? "#344d77" : "#dce8ff"));
        highlight();
    }
};
