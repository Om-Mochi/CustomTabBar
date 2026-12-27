/**
 * @file TabBarStyle.h
 * @brief Visual style (colors, metrics, borders, font) of TabBarWidget.
 */
#pragma once

#include <qcolor.h>
#include <qfont.h>
#include <qicon.h>
#include <qnamespace.h>
#include <qsize.h>

#include <QDialog>
#include <QColorDialog>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDialogButtonBox>
#include <QScrollArea>
#include <qtmetamacros.h>


/**
 * @brief Bit flags selecting which sides of a tab get a border.
 * @details Values can be combined with bitwise OR (the result must be cast back to BorderSide).
 */
enum BorderSide : uint8_t{
    None   = 0,
    Left   = 1<<0,
    Right  = 1<<1,
    Top    = 1<<2,
    Bottom = 1<<3,
    All    = 0b1111,

};
constexpr BorderSide operator|(BorderSide a, BorderSide b) {
    return static_cast<BorderSide>(static_cast<uint8_t>(a) | static_cast<uint8_t>(b));
}

constexpr BorderSide& operator|=(BorderSide& a, BorderSide b) {
    return a = a | b;
}
/**
 * @brief Collection of all appearance settings used when painting a TabBarWidget.
 * @details Defaults give a dark theme. Apply a modified copy with TabBarWidget::setTabBarStyle().
 * @code
 * TabBarStyle s = tabBar->getTabBarStyle();
 * s.colors.selected = QColor("#1e1e2e");
 * s.borders = BorderSide::Bottom;
 * tabBar->setTabBarStyle(s);
 * @endcode
 */
struct TabBarStyle
{
    struct Colors
    {
        QColor background = QColor("#191d22");
        QColor selected = QColor("#414141");
        QColor hover = QColor("#494b58");

        QColor border = QColor("#679cbb");
        QColor selectedBorder = QColor("#ffce8e");
        QColor hoverBorder = QColor("#9e8bb4");

        QColor title = Qt::white;
        QColor selectedTitle = Qt::white;
        QColor hoverTitle = Qt::white;
        
        QColor placeTabIndicatore = QColor("#00ca2c");
        QColor autoScrollEdgeIndicatore = QColor("#89c7b2");
        QColor outOfViewPortIndicatore = QColor("#89c7b2");

    } colors;

    struct Metrics
    {

        int tabSpacing = 1;
        int borderThickness = 1;
        int paddingLeftRight = 8;
        int paddingTopBottom = 4;
        QSize iconSize;
        

    } metrics;

    QFont font;
    BorderSide borders = BorderSide::Bottom;
};


class TabBarColorManager : public QDialog
{
    Q_OBJECT

public:

    explicit TabBarColorManager(
        TabBarStyle::Colors &colors,
        QWidget *parent = nullptr)
        : QDialog(parent),
          m_colors(colors),
          m_original(colors)
    {
        setWindowTitle("Tab Bar Color Manager");
        resize(420, 580);

        setModal(false);

        auto *mainLayout = new QVBoxLayout(this);

        auto *title = new QLabel("Tab Bar Color Manager", this);
        title->setStyleSheet(
            "font-size: 17px;"
            "font-weight: bold;"
            "padding: 5px;"
        );

        mainLayout->addWidget(title);

        auto *scroll = new QScrollArea(this);
        scroll->setWidgetResizable(true);

        auto *container = new QWidget(scroll);
        auto *layout = new QVBoxLayout(container);

        // Background
        addSection(layout, "Background");
        addColor(layout, "Background", m_colors.background);
        addColor(layout, "Selected", m_colors.selected);
        addColor(layout, "Hover", m_colors.hover);

        // Borders
        addSection(layout, "Borders");
        addColor(layout, "Border", m_colors.border);
        addColor(layout, "Selected Border", m_colors.selectedBorder);
        addColor(layout, "Hover Border", m_colors.hoverBorder);

        // Text
        addSection(layout, "Text");
        addColor(layout, "Title", m_colors.title);
        addColor(layout, "Selected Title", m_colors.selectedTitle);
        addColor(layout, "Hover Title", m_colors.hoverTitle);

        // Indicators
        addSection(layout, "Indicators");
        addColor(layout, "Place Tab Indicator", m_colors.placeTabIndicatore);
        addColor(layout, "Auto Scroll Edge Indicator",
                 m_colors.autoScrollEdgeIndicatore);
        addColor(layout, "Out Of Viewport Indicator",
                 m_colors.outOfViewPortIndicatore);

        layout->addStretch();

        scroll->setWidget(container);
        mainLayout->addWidget(scroll);

        // Dialog buttons
        auto *buttons = new QDialogButtonBox(
            QDialogButtonBox::Apply |
            QDialogButtonBox::Reset |
            QDialogButtonBox::Cancel,
            this
        );

        mainLayout->addWidget(buttons);

        connect(buttons->button(QDialogButtonBox::Apply),
                &QPushButton::clicked,
                this,
                [this]()
        {
            m_original = m_colors;
            emit colorsChanged();
        });

        connect(buttons->button(QDialogButtonBox::Reset),
                &QPushButton::clicked,
                this,
                [this]()
        {
            m_colors = TabBarStyle::Colors{};

            refresh();

            emit colorsChanged();
        });

        connect(buttons->button(QDialogButtonBox::Cancel),
                &QPushButton::clicked,
                this,
                &TabBarColorManager::cancelChanges);
    }


signals:

    // Emitted whenever any color changes
    void colorsChanged();


protected:

    void closeEvent(QCloseEvent *event) override
    {
        restoreOriginalColors();

        QDialog::closeEvent(event);
    }


private:

    TabBarStyle::Colors &m_colors;
    TabBarStyle::Colors m_original;

    QList<QPushButton*> m_colorButtons;
    QList<QColor*> m_colorValues;


    // Section heading
    void addSection(QVBoxLayout *layout,
                    const QString &name)
    {
        auto *label = new QLabel(name, this);

        label->setStyleSheet(
            "font-size: 13px;"
            "font-weight: bold;"
            "color: #d99c42;"
            "padding-top: 10px;"
        );

        layout->addWidget(label);
    }


    // Add individual color row
    void addColor(QVBoxLayout *layout,
                  const QString &name,
                  QColor &color)
    {
        auto *row = new QHBoxLayout;

        auto *label = new QLabel(name, this);

        auto *button = new QPushButton(this);
        button->setFixedSize(110, 32);

        m_colorButtons.append(button);
        m_colorValues.append(&color);

        updateButton(button, color);
connect(button, &QPushButton::clicked,
        this,
        [this, button, &color]()
{
    QColorDialog picker(color, this);

    picker.setOption(QColorDialog::DontUseNativeDialog, true);
    picker.setOption(QColorDialog::ShowAlphaChannel, true);

    picker.setWindowTitle("Choose Color");


connect(&picker, &QColorDialog::currentColorChanged,
        this,
        [this, button, &color](const QColor &newColor)
{
    if (newColor.isValid())
    {
        color = newColor.name();

        // Update color button
        updateButton(button, newColor);

        // Update actual tab bar
        emit colorsChanged();
    }
});


    if (picker.exec() == QDialog::Accepted)
    {
        QColor newColor = picker.selectedColor();

        if (newColor.isValid())
        {
            color = newColor.name();
            
            // Update color button
            updateButton(button, color.toRgb());

            // Notify main window to update tab bar
            emit colorsChanged();
        }
    }
});

        row->addWidget(label);
        row->addStretch();
        row->addWidget(button);

        layout->addLayout(row);
    }


    // Update color button appearance
    void updateButton(QPushButton *button,
                      const QColor &color)
    {
        button->setText(color.name(QColor::HexArgb));

        button->setStyleSheet(QString(
            "QPushButton {"
            "background-color: %1;"
            "border: 1px solid #888;"
            "border-radius: 5px;"
            "color: %2;"
            "}"
            "QPushButton:hover {"
            "border: 2px solid #d99c42;"
            "}"
        )
        .arg(color.name(QColor::HexArgb))
        .arg(color.lightness() < 128 ? "white" : "black"));
    }


    // Refresh all buttons
    void refresh()
    {
        for (int i = 0; i < m_colorButtons.size(); ++i)
        {
            updateButton(
                m_colorButtons[i],
                *m_colorValues[i]
            );
        }
    }


    // Restore last applied colors
    void restoreOriginalColors()
    {
        m_colors = m_original;

        refresh();

        emit colorsChanged();
    }


    // Cancel
    void cancelChanges()
    {
        restoreOriginalColors();

        reject();
    }
};
