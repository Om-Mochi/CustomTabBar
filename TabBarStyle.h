#pragma once


#include <qcolor.h>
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



class TabBarStyle{

    public:
    
    static QColor selectedColor;
    static QColor hoverColor;
    static QColor bgColor;
    static QColor borderColor;
    static QColor borderSelectedColor;
    static QColor borderHoveredColor;
    
    static int tabSpacing;
    static int borderThinkness;
    static QSize iconSize;
    static QFont m_tabFont;

    static BorderSide borderTabs; 

    static int paddingLeftRight;
    static int paddingTopBottom;

};