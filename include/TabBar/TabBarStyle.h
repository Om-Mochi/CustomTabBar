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

