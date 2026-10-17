#pragma once 

#include <cstdint>
#include <qcolor.h>
#include <qfont.h>
#include <qobject.h>
#include <qpainter.h>
#include <qsize.h>
#include <qtmetamacros.h>

#include <qwidget.h>
#include <qwindowdefs.h>


enum class Visibility
{
    Always,
    Hover,
    Activated,
    HoverAndActivated,
    Manual
};


enum class ComponentSide{
    Left,
    Right,
    Center,
    Top,
    Bottom
};


using ComponentType = std::uint32_t;


class Component:public QObject{

    Q_OBJECT
    
    public:

    explicit Component(QObject *parent=nullptr);
    virtual ~Component() = default;
    
    virtual void paint(QPainter&p) =  0;
    
    virtual QSize getSize() const =0;
    virtual void setSize(QSize size)=0;

    virtual ComponentSide getComponentSide() const=0;
    virtual void setComponentSide(ComponentSide side)=0;

    virtual Visibility getVisibility() const=0;
    virtual void setVisibility(Visibility v)=0;

    virtual QRect getRect() const=0;
    virtual void setRect(QRect rect)=0 ;

    virtual bool isMouseOver()const=0;
    virtual void setMouseOver(bool f)=0;    
    
    virtual void setClickable(bool enable=true)=0;
    virtual bool isClickable()=0;

    virtual void setToggleState(bool toggle_state=false)=0;
    virtual void flipToggleState()=0;
    virtual bool getToggleState()=0;


    virtual void hide()=0;
    virtual void show()=0;
    virtual bool isHidden()=0;

    virtual void setComponentType(ComponentType compo_type)=0;
    virtual ComponentType getComponentType()=0;
    
signals:
    
    void whenMouseEnter(Component* component);
    void whenMouseLeave(Component* component);
    void whenPressed(Component* component);

};

