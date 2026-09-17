#pragma once 

#include <cstdint>
#include <qcolor.h>
#include <qfont.h>
#include <qobject.h>
#include <qpainter.h>
#include <qsize.h>
#include <qtmetamacros.h>

#include <qwindowdefs.h>

class TabBarWidget;

enum class Visibility
{
    Always,
    Hover,
    Selected,
    HoverAndSelected,
    Manual
};


enum class ComponentSide{
    Left,
    Right,
    Center,
    Top,
    Bottom
};


struct PaintOption{
    QColor color;
    QFont font;
};


using ComponentType = std::uint32_t;


class TabComponents:public QObject{

    Q_OBJECT
    
    public:

    explicit TabComponents(QObject *parent=nullptr);
    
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

    virtual void hide()=0;
    virtual void show()=0;
    virtual bool isHidden()=0;

    virtual void setComponentType(ComponentType compo_type)=0;
    virtual ComponentType getComponentType()=0;
    
signals:
    
    virtual void whenMouseEnter(int id,TabComponents* component);
    virtual void whenMouseLeave(int id,TabComponents* component);
    virtual void whenPressed(int id,TabComponents* component);

};

