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
        QColor background = QColor("#253333");
        QColor selected = QColor("#283b53");
        QColor hover = QColor("#568b66");

        QColor border = QColor("#8c6e8f");
        QColor selectedBorder = QColor("#a9d0ff");
        QColor hoverBorder = QColor("#9affb0");

        QColor title = Qt::white;
        QColor selectedTitle = Qt::white;
        QColor hoverTitle = Qt::white;
        
        QColor placeTabIndicatore = QColor("#93ffbc");
        QColor autoScrollEdgeIndicatore = QColor("#cdff93");
        QColor outOfViewPortIndicatore = QColor("#fd5d51");

        QColor scrollButton=QColor("#8082a5");
        QColor scrollButtonHover=QColor("#9ca1ff");
        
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