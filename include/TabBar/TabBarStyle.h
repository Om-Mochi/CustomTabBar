#pragma once


#include <qcolor.h>
#include <qfont.h>
#include <qicon.h>
#include <qsize.h>

enum BorderSide : uint8_t{
    None   = 0,
    Left   = 1<<0,
    Right  = 1<<1,
    Top    = 1<<2,
    Bottom = 1<<3,
    All    = 0b1111,

};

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


        
    } colors;

    struct Metrics
    {

        int tabSpacing = 3;
        int borderThickness = 1;
        int paddingLeftRight = 8;
        int paddingTopBottom = 4;
        QSize iconSize;
        

    } metrics;

    QFont font;
    BorderSide borders = BorderSide::Bottom;
};