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
    // Hidden entirely.
    Hide,
    // Always drawn.
    Always,
    // Drawn on hover only.
    Hover,
    // Drawn when selected only.
    Selected,
    // Drawn on hover or selection.
    HoverAndSelected
};



enum class ComponentSide{
    // Left-aligned inside the tab bounds.
    Left,
    // Right-aligned inside the tab bounds.
    Right,
    // Reserved for future placement modes.
    Center,
    // Reserved for future placement modes.
    Top,
    // Reserved for future placement modes.
    Bottom
};


struct PaintOption{
    QColor color;
    QFont font;
};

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
    

signals:
    
    virtual void whenMouseEnter(int id,TabComponents* component);
    virtual void whenMouseLeave(int id,TabComponents* component);
    virtual void whenPressed(int id,TabComponents* component);









};

