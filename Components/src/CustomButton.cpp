#include "CustomButton.h"
#include "ComponentInterface.h"

#include <qcolor.h>
#include <qdebug.h>
#include <qglobal.h>
#include <qobject.h>
#include <qpainter.h>
#include <qsize.h>


CustomButton::CustomButton(QObject* parent):Component(parent){
}

void CustomButton::setIcon(const QIcon &icon)
{
    this->m_icon = icon;
}

const QIcon &CustomButton::getIcon() const
{
    return m_icon;
}

void CustomButton::setBgColor(const QColor &color)
{
    m_bgColor = color;
}

const QColor &CustomButton::getBgColor() const
{
    return m_bgColor;
}

void CustomButton::setBorderColor(const QColor &color)
{
    m_borderColor = color;
}

const QColor &CustomButton::getBorderColor() const
{
    return m_borderColor;
}

void CustomButton::setBorderThickness(int thickness)
{
    m_borderThickness = thickness;
}

int CustomButton::getBorderThickness() const
{
    return m_borderThickness;
}

void CustomButton::setVisibility(Visibility v)
{
    m_visibility = v;
}

Visibility CustomButton::getVisibility() const
{
    return m_visibility;
}

bool CustomButton::isHovered() const
{
    return m_hovered;
}


void CustomButton::setSize(QSize size){
    m_size=size;
}
QSize CustomButton::getSize()const {return m_size;}


QRect CustomButton::getRect()  const {
    return m_rect;
}

void CustomButton::setRect(QRect rect){
    m_rect=rect;

}

bool CustomButton::isMouseOver()const{
    return m_mouseOver;
}
void CustomButton::setMouseOver(bool f) {
    m_mouseOver=f;
}

ComponentSide CustomButton::getComponentSide()const{
    return m_side;
}


void CustomButton::setComponentSide(ComponentSide side){
    m_side=side;
}


void CustomButton::setClickable(bool enable){
    m_clickable=enable;
}

bool CustomButton::isClickable(){return m_clickable;}

    
void CustomButton::setToggleState(bool state){
    toggle_state=state;
}
void CustomButton::flipToggleState(){
    if (toggle_state){
        toggle_state=false;
    }
    else {
        toggle_state=true;
    }
}

bool CustomButton::getToggleState(){
    return toggle_state;
}


void CustomButton::setIcon(QIcon& icon){
    m_icon=icon;
}

QIcon CustomButton::getIcon(){
    return m_icon;
}

void CustomButton::setBgColor(QColor& color){
    m_bgColor=color;
}
QColor CustomButton::getBgColor(){
    return m_bgColor;

}

void CustomButton::hide(){
    m_hidden=true;
}

void CustomButton::show(){
    m_hidden=false;
}

bool CustomButton::isHidden(){
    return m_hidden;
}


void CustomButton::setComponentType(ComponentType compo_type){
    m_component_type=compo_type;
}
ComponentType CustomButton::getComponentType(){ return m_component_type;}


void CustomButton::paint(QPainter& p){
    if(isHidden())return;

    if (m_bgColor.isValid()){
        
        p.fillRect(m_rect,m_bgColor);
    }
    m_icon.paint(&p, m_rect);

}


