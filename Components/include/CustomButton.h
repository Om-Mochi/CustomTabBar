#pragma  once
#include "ComponentInterface.h"

#include <qcolor.h>
#include <qglobal.h>
#include <qicon.h>
#include <qobject.h>
#include <qpainter.h>
#include <qsize.h>
#include <qstringmatcher.h>
#include <qtmetamacros.h>
#include <qwindowdefs.h>

class TabBarWidget;
class CustomButton:public Component
{
    Q_OBJECT

public:
    CustomButton(QObject* parent=nullptr);

    void setIcon(const QIcon &icon);
    const QIcon &getIcon() const;

    void setBgColor(const QColor &color);
    const QColor &getBgColor() const;

    void setBorderColor(const QColor &color);
    const QColor &getBorderColor() const;

    void setBorderThickness(int thickness);
    int getBorderThickness() const;

    void setVisibility(Visibility v = Visibility::Always) override;
    Visibility getVisibility() const override;

    bool isHovered() const;

    void setIcon(QIcon& icon);
    QIcon getIcon();
    
    void setBgColor(QColor& color);
    QColor getBgColor();


    void setSize(QSize size) override;
    QSize getSize() const override ;

    void paint(QPainter& p) override;
    
    ComponentSide getComponentSide() const override;
    void setComponentSide(ComponentSide side) override;

    bool isMouseOver()const override;
    void setMouseOver(bool f) override;

    QRect getRect() const override;
    void setRect(QRect rect) override;

    void setClickable(bool enable=true)override;
    bool isClickable()override;
    
    void setToggleState(bool toggle_state=false)override;
    void flipToggleState()override;

    bool getToggleState()override;



    void hide()override;
    void show()override;
    bool isHidden()override;

    void setComponentType(ComponentType compo_type)override;
    ComponentType getComponentType()override;

private:

    friend class TabBarWidget;
    QIcon m_icon;
    QColor m_bgColor;
    QColor m_borderColor;
    int m_borderThickness = 0;
    ComponentSide side=ComponentSide::Right;
    QSize m_size=QSize(18,18);
    bool m_hovered = false;
    ComponentSide m_side=ComponentSide::Left;
    ComponentType m_component_type;
    Visibility m_visibility = Visibility::Always;
    bool m_mouseOver=false;
    QRect m_rect;
    bool m_clickable=true;
    bool m_hidden=true;
    bool toggle_state=true;
};
