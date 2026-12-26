/**
 * @file ComponentInterface.h
 * @brief Abstract interface for small paintable UI parts ("components") that live inside a tab.
 * @details A component is anything drawn inside a tab - an icon button, a title text, a
 * close button, a badge, ... TabBarWidget owns the layout and hit-testing; each Component
 * only knows how to paint itself and keeps its own size, rect, visibility policy and
 * mouse-over / toggle state.
 */
#pragma once 

#include <csignal>
#include <cstdint>
#include <qcolor.h>
#include <qfont.h>
#include <qobject.h>
#include <qpainter.h>
#include <qsize.h>
#include <qtmetamacros.h>

#include <qwidget.h>
#include <qwindowdefs.h>


/**
 * @brief Rule that decides when a component is shown inside a tab.
 * @see TabBarWidget::updateComponentShowOrHideState()
 */
enum class Visibility
{
    /** Shown in every state of the tab. */
    Always,
    /** Shown only while the tab is hovered. */
    Hover,
    /** Shown only while the tab is selected. */
    Activated,
    /** Shown while the tab is hovered or selected. */
    HoverAndActivated,
    /** Never changed automatically; the owner shows/hides the component itself. */
    Manual
};


/**
 * @brief Side of the tab a component is aligned to.
 * @note TabBarWidget currently lays out only Left and Right components; the other values are reserved.
 */
enum class ComponentSide{
    /** Aligned to the left edge, stacked left to right. */
    Left,
    /** Aligned to the right edge, stacked right to left. */
    Right,
    /** Reserved: centered in the tab. */
    Center,
    /** Reserved: aligned to the top edge. */
    Top,
    /** Reserved: aligned to the bottom edge. */
    Bottom
};


/**
 * @brief Numeric tag used to identify the kind of a component (icon, title, close button, custom...).
 * @see TabBarWidget::initComponentType()
 */
using ComponentType = std::uint32_t;


/**
 * @brief Abstract base class of every paintable part of a tab.
 * @details Derive from this class and implement all pure virtual functions, then attach the
 * instance with TabBarWidget::setTabComponent() (one tab) or
 * TabBarWidget::setSharedTabComponent() (all tabs). The component's rect is expressed in
 * the coordinate system of the tab it is painted in (the tab's top-left is the origin when
 * the tab is rendered to its cached pixmap).
 */
class Component:public QObject{

    Q_OBJECT
    
    public:
    /**
     * @brief Constructs a component.
     * @param parent Optional QObject parent that owns the component.
     */
    explicit Component(QObject *parent=nullptr);
    virtual ~Component() = default;
    
    /**
     * @brief Paints the component using its current rect.
     * @param p Painter to draw with; already targeted at the tab's surface.
     */
    virtual void paint(QPainter&p) =  0;
    
    /** @brief Returns the preferred size of the component in pixels. */
    virtual QSize getSize() const =0;

    /**
     * @brief Sets the preferred size of the component.
     * @param size New size in pixels.
     */
    virtual void setSize(QSize size)=0;

    /** @brief Returns the side of the tab the component is aligned to. */
    virtual ComponentSide getComponentSide() const=0;

    /**
     * @brief Sets the side of the tab the component is aligned to.
     * @param side New alignment side.
     */
    virtual void setComponentSide(ComponentSide side)=0;

    /** @brief Returns the rule that decides when the component is shown. */
    virtual Visibility getVisibility() const=0;

    /**
     * @brief Sets the rule that decides when the component is shown.
     * @param v New visibility policy.
     */
    virtual void setVisibility(Visibility v)=0;


    /** @brief Returns the rectangle the component was last placed at (tab-local coordinates). */
    virtual QRect getRect() const=0;

    /**
     * @brief Stores the rectangle the component occupies; used for painting and hit-testing.
     * @param rect Rectangle in tab-local coordinates (an empty QRect for a hidden component).
     */
    virtual void setRect(const QRect& rect)=0 ;

    /** @brief Returns true while the mouse pointer is over this component. */
    virtual bool isMouseOver()const=0;

    /**
     * @brief Sets the mouse-over flag; called by TabBarWidget on enter/leave.
     * @param f true when the pointer entered the component, false when it left.
     */
    virtual void setMouseOver(bool f)=0;    
    
    /**
     * @brief Enables or disables mouse interaction with the component.
     * @param enable true to make the component clickable.
     */
    virtual void setClickable(bool enable=true)=0;

    /** @brief Returns true if the component reacts to mouse presses. */
    virtual bool isClickable()const=0;

    /**
     * @brief Sets the component's on/off (toggle) state.
     * @param toggle_state New state.
     */
    virtual void setToggleState(bool toggle_state=false)=0;

    /** @brief Inverts the toggle state; called by TabBarWidget on every mouse press. */
    virtual void flipToggleState()=0;
    virtual bool getToggleState()const=0;
    
    virtual void disableHideOnToggled(bool disable=false)=0;
    virtual bool isDisableHideOnToggled()const=0;

    virtual void setTextColor(const QColor& color)=0;


    /** @brief Marks the component hidden (it is then skipped by layout, painting and hit-testing). */
    virtual void hide()=0;
    virtual void show()=0;
    virtual bool isHidden()const=0;

    /**
     * @brief Tags the component with a type id so it can be found later.
     * @param compo_type Type id, normally obtained from TabBarWidget::initComponentType().
     */
    virtual void setComponentType(ComponentType compo_type)=0;

    /** @brief Returns the type id of the component. */
    virtual ComponentType getComponentType()const=0 ;
    
};

