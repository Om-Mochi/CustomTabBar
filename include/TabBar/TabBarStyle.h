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
        QColor background = QColor("#20252b");
        QColor selected = QColor("#5f5f5f");
        QColor hover = QColor("#585e7c");

        QColor border = QColor("#ffffff");
        QColor selectedBorder = QColor("#ffbf5e");
        QColor hoverBorder = QColor("#dec1ff");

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