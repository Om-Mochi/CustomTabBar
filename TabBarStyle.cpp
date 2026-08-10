#include <TabBarStyle.h>

#include <qcolor.h>
#include <qfont.h>
#include <qsize.h>



QColor TabBarStyle::selectedColor = QColor(50,100,200);
QColor TabBarStyle::hoverColor = QColor(70,70,70);
QColor TabBarStyle::bgColor = QColor(45,45,45);
QColor TabBarStyle::borderColor=QColor(255, 219, 162);
QColor TabBarStyle::borderSelectedColor=QColor(0, 0, 0);
QColor TabBarStyle::borderHoveredColor=QColor(102, 141, 76);


QFont TabBarStyle::m_tabFont=QFont();
//QIcon TabBarStyle::tabCloseIcon = QIcon();

QSize TabBarStyle::iconSize=QSize(16,16);
int TabBarStyle::borderThinkness=2;
int TabBarStyle::tabSpacing=1;
BorderSide TabBarStyle::borderTabs=BorderSide::Bottom; 


int TabBarStyle::paddingLeftRight=8;
int TabBarStyle::paddingTopBottom=4;
