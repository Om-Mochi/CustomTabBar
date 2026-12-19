#include "CustomButton.h"
#include "ComponentInterface.h"

#include <qcolor.h>
#include <qdebug.h>
#include <qglobal.h>
#include <qobject.h>
#include <qpainter.h>
#include <qsize.h>


CustomButton::CustomButton(QObject* parent):Component(parent){}

void CustomButton::paint(QPainter& p){
    if(isHidden())return;

    if (m_bgColor.isValid()){
        
        p.fillRect(m_rect,m_bgColor);
    }
    m_icon.paint(&p, m_rect);

}


