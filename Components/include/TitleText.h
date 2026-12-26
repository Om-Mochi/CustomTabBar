
#pragma once

#include "ComponentInterface.h"

#include <QColor>
#include <QFont>
#include <QFontMetrics>
#include <QPainter>
#include <QRect>
#include <QString>
#include <QSize>

class TitleText : public Component
{
    Q_OBJECT

public:
    explicit TitleText();
    
    void setText(const QString& text)           { m_text = text; }
    void setFont(const QFont& font)             { m_font = font; }
    void setTextColor(const QColor& color)      override{ m_textColor = color; }
    void setElideMode(Qt::TextElideMode mode)   { m_elideMode = mode; }
    void setAlignment(Qt::Alignment alignment)  { m_alignment = alignment; }
    
    QString getText()                           const { return m_text; }
    const QFont& getFont()                      const { return m_font; }
    const QColor& getTextColor()                const { return m_textColor; }
    Qt::TextElideMode getElideMode()            const { return m_elideMode; }
    Qt::Alignment getAlignment()                const { return m_alignment; }

    void setSize(QSize size)                    override {}
    void show()                                 override { m_hidden = false; }
    void hide()                                 override { m_hidden = true; }
    void flipToggleState()                      override { m_toggleState = !m_toggleState; }
    void setRect(const QRect& rect)             override { m_rect = rect; }
    void setMouseOver(bool enable)              override { m_mouseOver = enable; }
    void setClickable(bool enable = true)       override { m_clickable = enable; }
    void setToggleState(bool state = false)     override { m_toggleState = state; }
    void setComponentType(ComponentType type)   override { m_componentType = type;}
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

    void disableHideOnToggled(bool disable=false) override{m_disableHideOnToggle = disable;}


    void setVisibility(Visibility v = Visibility::Always) override {
        m_visibility = v;
    }
    
    QSize getSize() const override
    {
        QFontMetrics fm(m_font);
        return QSize(fm.horizontalAdvance(m_text), fm.height());
    }
    
    void paint(QPainter& p) override;
    
signals:
    void textChanged(int tabId, TitleText& text);

private:
    
    QString m_text;
    QFont m_font;
    QRect m_rect;
    ComponentType m_componentType;

    QColor m_textColor = Qt::white;
    Qt::Alignment m_alignment = Qt::AlignVCenter | Qt::AlignLeft;
    ComponentSide m_side = ComponentSide::Left;
    Qt::TextElideMode m_elideMode = Qt::ElideRight;
    Visibility m_visibility = Visibility::Always;

    bool m_mouseOver    = false;
    bool m_clickable    = false;
    bool m_hidden       = true;
    bool m_toggleState  = false;
    bool m_disableHideOnToggle = false;

};