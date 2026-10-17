#include "TitleText.h"
#include "ComponentInterface.h"
#include <qdebug.h>
#include <qglobal.h>
#include <qpainter.h>
#include <qsize.h>
#include <qwindowdefs.h>

TitleText::TitleText()
    : Component()
{

}

void TitleText::setText(const QString &text)
{
    m_text = text;
}

const QString TitleText::getText()
{
    return m_text;
}

void TitleText::setFont(const QFont &font)
{
    m_font = font;
}

const QFont &TitleText::getFont() const
{
    return m_font;
}

void TitleText::setTextColor(const QColor &color)
{
    m_textColor = color;
}

const QColor &TitleText::getTextColor() const
{
    return m_textColor;
}

void TitleText::setElideMode(Qt::TextElideMode mode)
{
    m_elideMode = mode;
}

Qt::TextElideMode TitleText::getElideMode() const
{
    return m_elideMode;
}

void TitleText::setAlignment(Qt::Alignment alignment)
{
    m_alignment = alignment;
}

Qt::Alignment TitleText::getAlignment() const
{
    return m_alignment;
}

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

    QFontMetrics fm(m_font);

    return QSize(
        fm.horizontalAdvance(m_text),
        fm.height()
    );
}
void TitleText::setSize(QSize size){

}

void TitleText::setClickable(bool enable){
    m_clickable=enable;

}
bool TitleText::isClickable(){return m_clickable;}

 
void TitleText::setToggleState(bool state){
    toggle_state=state;
}
void TitleText::flipToggleState(){
    if (toggle_state){
        toggle_state=false;
    }
    else {
        toggle_state=true;
    }
}
bool TitleText::getToggleState(){
    return toggle_state;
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

void TitleText::hide(){
    m_hidden=true;
}
void TitleText::show(){
    m_hidden=false;
}
bool TitleText::isHidden(){
    return m_hidden;
}

void TitleText::setComponentType(ComponentType compo_type){
    m_component_type=compo_type;
}
ComponentType TitleText::getComponentType(){ return m_component_type;}

void TitleText::paint(QPainter& p){
    
    if(isHidden())return;
    p.setPen(m_textColor);
    p.setFont(m_font);
    p.drawText(m_rect,
               Qt::AlignVCenter,
               m_text);

    //p.drawRect(m_rect);
}