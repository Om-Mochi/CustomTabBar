#pragma  once
#include "TabBar/TabComponents.h"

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
class CustomButton:public TabComponents
{
    Q_OBJECT

public:
    // Small icon-bearing component used for tab affordances like close buttons.
    CustomButton(QObject* parent=nullptr);

    // Icon
    void setIcon(const QIcon &icon);
    const QIcon &getIcon() const;

    // Background color
    void setBgColor(const QColor &color);
    const QColor &getBgColor() const;

    // Border color
    void setBorderColor(const QColor &color);
    const QColor &getBorderColor() const;

    // Border thickness
    void setBorderThickness(int thickness);
    int getBorderThickness() const;

    // Visibility
    void setVisibility(Visibility v = Visibility::Always) override;
    Visibility getVisibility() const override;

    // Hover state
    bool isHovered() const;

    void setIcon(QIcon& icon);
    QIcon getIcon();
    
    void setBgColor(QColor& color);
    QColor getBgColor();


    void setSize(QSize size) override;
    QSize getSize() const override ;

    // Paints the optional background and icon inside the assigned rect.
    void paint(QPainter& p) override;
    
    ComponentSide getComponentSide() const override;
    void setComponentSide(ComponentSide side) override;

    bool isMouseOver()const override;
    void setMouseOver(bool f) override;

    QRect getRect() const override;
    void setRect(QRect rect) override;

    void setClickable(bool enable=true)override;
    bool isClickable()override;
    

    


private:

    friend class TabBarWidget;
    // TabBarWidget owns placement and event wiring for these shared tab components.
    TabBarWidget* m_ptabbar;
    QIcon m_icon;
    QColor m_bgColor;
    QColor m_borderColor;
    int m_borderThickness = 0;
    ComponentSide side=ComponentSide::Right;
    QSize m_size=QSize(18,18);
    bool m_hovered = false;
    ComponentSide m_side=ComponentSide::Left;
    
    Visibility m_visibility = Visibility::Always;
    bool m_mouseOver=false;
    QRect m_rect;
    bool clickable=true;
};
