#include "Debug.hpp"
#include "TabComponents.h"
#include <qcolor.h>
#include <CustomButton.h>
#include <qdebug.h>
#include <qglobal.h>
#include <qobject.h>
#include <qpainter.h>
#include <qsize.h>


CustomButton::CustomButton(QObject* parent):TabComponents(parent){
}

void CustomButton::setIcon(const QIcon &icon)
{
    this->m_icon = icon;
}

const QIcon &CustomButton::getIcon() const
{
    return m_icon;
}

// Background color
void CustomButton::setBgColor(const QColor &color)
{
    m_bgColor = color;
}

const QColor &CustomButton::getBgColor() const
{
    return m_bgColor;
}

// Border color
void CustomButton::setBorderColor(const QColor &color)
{
    m_borderColor = color;
}

const QColor &CustomButton::getBorderColor() const
{
    return m_borderColor;
}

// Border thickness
void CustomButton::setBorderThickness(int thickness)
{
    m_borderThickness = thickness;
}

int CustomButton::getBorderThickness() const
{
    return m_borderThickness;
}

// Visibility
void CustomButton::setVisibility(Visibility v)
{
    m_visibility = v;
}

Visibility CustomButton::getVisibility() const
{
    return m_visibility;
}

// Hover state
bool CustomButton::isHovered() const
{
    return m_hovered;
}


void CustomButton::setButtonString(const QString str){
    m_buttonText=str;
}
QString CustomButton::getButtonString(){return m_buttonText;}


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


void CustomButton::paint(QPainter& p){
    p.fillRect(m_rect,m_bgColor);
    m_icon.paint(&p, m_rect);
    qDebug()<<m_rect;

    Debug::success("PAinting Buuton");
}












































