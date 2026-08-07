#pragma once


#include <qcolor.h>
#include <qicon.h>
#include <qsize.h>


class TabBarStyle{

    public:
    
    static QColor selectedColor;
    static QColor hoverColor;
    static QColor bgColor;
    static QColor borderColor;

    static QSize iconSize;
    static QFont m_tabFont;

    static int paddingLeftRight;
    static int paddingTopBottom;

};