
#pragma once

#include "ComponentInterface.h"

#include <QColor>
#include <QIcon>
#include <QPainter>
#include <QSize>

class TabBarWidget;

class CustomButton : public Component
{
    Q_OBJECT

public:
    explicit CustomButton(QObject* parent = nullptr);
    
    void setIcon(const QIcon& icon)             { m_icon = icon; }
    void setBgColor(const QColor& color)        { m_bgColor = color; }
    void setBorderColor(const QColor& color)    { m_borderColor = color; }
    void setTextColor(const QColor& color)      override{ m_textColor = color; }
    void setBorderThickness(int thickness)      { m_borderThickness = thickness; }

    QIcon getIcon()                             const { return m_icon; }
    const QColor& getBgColor()                  const { return m_bgColor; }
    const QColor& getBorderColor()              const { return m_borderColor; }
    const QColor& getTextColor()                const { return m_textColor; }
    int getBorderThickness()                    const { return m_borderThickness; }
    
    void show()                                 override { m_hidden = false; }
    void hide()                                 override { m_hidden = true; }
    void flipToggleState()                      override { m_toggleState = !m_toggleState; }
    void setSize(QSize size)                    override { m_size = size; }
    void setRect(const QRect& rect)             override { m_rect = rect; }
    void setMouseOver(bool enable)              override { m_mouseOver = enable; }
    void setClickable(bool enable = true)       override { m_clickable = enable; }
    void setToggleState(bool state = false)     override { m_toggleState = state; }
    void setComponentType(ComponentType type)   override {m_componentType = type;}
    void setComponentSide(ComponentSide side)   override { m_side = side; }

    bool getToggleState()                       const override { return m_toggleState; }
    bool isHidden()                             const override { return m_hidden; }
    bool isClickable()                          const override { return m_clickable; }
    bool isMouseOver()                          const override { return m_mouseOver; }
    bool isDisableHideOnToggled()               const override { return m_disableHideOnToggle;}
    QRect getRect()                             const override { return m_rect; }
    Visibility getVisibility()                  const override { return m_visibility; }
    ComponentSide getComponentSide()            const override { return m_side; }
    ComponentType getComponentType()            const override { return m_componentType; }
    QSize getSize()                             const override { return m_size; }

    void disableHideOnToggled(bool disable=false) override{m_disableHideOnToggle = disable;}


    void setVisibility(Visibility v = Visibility::Always) override {
        m_visibility = v;
    }

    void paint(QPainter& p) override;

private:
    friend class TabBarWidget;

    QIcon  m_icon;
    QColor m_bgColor;
    QColor m_borderColor;
    QRect  m_rect;
    ComponentType m_componentType;
    QColor m_textColor = Qt::white;
    
    int m_borderThickness = 0;
    QSize m_size = QSize(18, 18);
    ComponentSide m_side = ComponentSide::Left;
    Visibility m_visibility = Visibility::Always;

    bool m_mouseOver    = false;
    bool m_clickable    = true;
    bool m_hidden       = true;
    bool m_toggleState  = false;
    bool m_disableHideOnToggle = true;
};