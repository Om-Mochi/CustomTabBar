#pragma once

#include "TabBar/TabComponents.h"

#include <QColor>
#include <QFont>
#include <QString>
#include <qobject.h>
#include <qpainter.h>
#include <qsize.h>

class TitleText : public TabComponents
{
    Q_OBJECT

public:
    explicit TitleText();

    // Text
    void setText(const QString &text);
    const QString getText() ;

    // Font
    void setFont(const QFont &font);
    const QFont &getFont() const;

    // Text Color
    void setTextColor(const QColor &color);
    const QColor &getTextColor() const;

    // Elide (optional)
    void setElideMode(Qt::TextElideMode mode);
    Qt::TextElideMode getElideMode() const;

    // Alignment
    void setAlignment(Qt::Alignment alignment);
    Qt::Alignment getAlignment() const;

    // Visibility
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
    

signals:
    void textChanged(int tabId, TitleText &text);

private:
    friend class TabBarWidget;
    QString m_text;
    QFont m_font;
    QColor m_textColor = Qt::white;
    Qt::Alignment m_alignment = Qt::AlignVCenter | Qt::AlignLeft;
    ComponentSide m_side=ComponentSide::Left;

    Qt::TextElideMode m_elideMode = Qt::ElideRight;
    Visibility m_visibility = Visibility::Always;
    bool m_mouseOver=false;
    QRect m_rect=QRect();
    bool clickable=false;

};