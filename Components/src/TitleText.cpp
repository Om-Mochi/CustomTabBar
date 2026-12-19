#include "TitleText.h"
#include "ComponentInterface.h"
#include <qdebug.h>
#include <qglobal.h>
#include <qpainter.h>
#include <qsize.h>
#include <qwindowdefs.h>

TitleText::TitleText() : Component(){}

void TitleText::paint(QPainter& p){
    
    if(isHidden())return;
    p.setPen(m_textColor);
    p.setFont(m_font);
    p.drawText(m_rect,
               Qt::AlignVCenter,
               m_text);

    //p.drawRect(m_rect);
}