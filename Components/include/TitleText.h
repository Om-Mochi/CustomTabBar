#pragma once
#include "ComponentInterface.h"


#include <QColor>
#include <QFont>
#include <QString>
#include <qobject.h>
#include <qpainter.h>
#include <qsize.h>

class TitleText : public Component
{
    Q_OBJECT

public:
    explicit TitleText();

    void setText(const QString &text);
    const QString getText() ;

    void setFont(const QFont &font);
    const QFont &getFont() const;

    void setTextColor(const QColor &color);
    const QColor &getTextColor() const;

    void setElideMode(Qt::TextElideMode mode);
    Qt::TextElideMode getElideMode() const;

    void setAlignment(Qt::Alignment alignment);
    Qt::Alignment getAlignment() const;

    void setVisibility(Visibility v = Visibility::Always) override;
    Visibility getVisibility() const override;

    QSize getSize()const override;
    void setSize(QSize size)override;

    ComponentSide getComponentSide() const override;
    void setComponentSide(ComponentSide side) override;


    void paint(QPainter& p) override;


    QRect getRect()const override;
    void setRect(QRect rect) override;


    bool isMouseOver()const override;
    void setMouseOver(bool f) override;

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


signals:
    void textChanged(int tabId, TitleText &text);

private:
    friend class TabBarWidget;
    QString m_text;
    QFont m_font;
    QColor m_textColor = Qt::white;
    Qt::Alignment m_alignment = Qt::AlignVCenter | Qt::AlignLeft;
    ComponentSide m_side=ComponentSide::Left;
    ComponentType m_component_type;
    Qt::TextElideMode m_elideMode = Qt::ElideRight;
    Visibility m_visibility = Visibility::Always;
    bool m_mouseOver=false;
    QRect m_rect=QRect();
    bool m_clickable=false;
    bool m_hidden=false;

    bool toggle_state=true;

};