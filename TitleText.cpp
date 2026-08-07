#include "TitleText.h"
#include "TabComponents.h"
#include <qpainter.h>
#include <qsize.h>
#include <qwindowdefs.h>

TitleText::TitleText()
    : TabComponents()
{

}

// Text
void TitleText::setText(const QString &text)
{
    m_text = text;
}

const QString &TitleText::getText() const
{
    return m_text;
}

// Font
void TitleText::setFont(const QFont &font)
{
    m_font = font;
}

const QFont &TitleText::getFont() const
{
    return m_font;
}

// Text Color
void TitleText::setTextColor(const QColor &color)
{
    m_textColor = color;
}

const QColor &TitleText::getTextColor() const
{
    return m_textColor;
}

// Elide Mode
void TitleText::setElideMode(Qt::TextElideMode mode)
{
    m_elideMode = mode;
}

Qt::TextElideMode TitleText::getElideMode() const
{
    return m_elideMode;
}

// Alignment
void TitleText::setAlignment(Qt::Alignment alignment)
{
    m_alignment = alignment;
}

Qt::Alignment TitleText::getAlignment() const
{
    return m_alignment;
}

// Visibility
void TitleText::setVisibility(Visibility v)
{
    m_visibility = v;
}

Visibility TitleText::getVisibility() const
{
    return m_visibility;
}

QSize TitleText::getSize() const
{
    QFontMetrics fm(TabBarStyle::m_tabFont);

    return QSize(
        fm.horizontalAdvance(m_text),
        fm.height()
    );
}
void TitleText::setSize(QSize size){

}



ComponentSide TitleText::getComponentSide()const{
    return m_side;
}


void TitleText::setComponentSide(ComponentSide side){
    m_side=side;
}



QRect TitleText::getRect()const {
    return m_rect;
}

void TitleText::setRect(QRect rect){
    m_rect=rect;
}

bool TitleText::isMouseOver()const{
    return m_mouseOver;
}
void TitleText::setMouseOver(bool f) {
    m_mouseOver=f;
}



void TitleText::paint(QPainter& p){
    
    p.setPen(Qt::white);
    p.setFont(TabBarStyle::m_tabFont);
    
    p.drawText(m_rect,
               Qt::AlignVCenter,
               m_text);

    //p.drawRect(m_rect);
}