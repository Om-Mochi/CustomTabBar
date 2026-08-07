#include <TabBarStyle.h>

#include <qcolor.h>
#include <qfont.h>

QColor TabBarStyle::selectedColor = QColor(50,100,200);
QColor TabBarStyle::hoverColor = QColor(70,70,70);
QColor TabBarStyle::bgColor = QColor(45,45,45);
QColor TabBarStyle::borderColor=QColor(45,45,45);
QFont TabBarStyle::m_tabFont=QFont();
//QIcon TabBarStyle::tabCloseIcon = QIcon();

QSize TabBarStyle::iconSize=QSize(16,16);

int TabBarStyle::paddingLeftRight=8;
int TabBarStyle::paddingTopBottom=4;
