/**
 * @file TabBarWidget.h
 * @brief Custom-painted, scrollable and drag-reorderable tab bar widget.
 * @details TabBarWidget does not use QTabBar. It keeps its own list of Tab objects and
 * draws them itself.
 * - **Components:** every tab is made of Component objects (icon button, title text, close
 *   button, user components). Components can belong to one tab or be shared by all tabs.
 * - **Rendering:** each tab is painted once into a cached QPixmap (Tab::tabPix). paintEvent()
 *   only blits the cached pixmaps of the visible tabs.
 * - **Layout:** only the tabs inside the viewport are laid out (layoutVisibleTabsOnly()).
 *   Scrolling is done by mouse wheel or by auto-scroll while dragging near an edge.
 * - **Animation:** the width change caused by hover/select is animated with TabAnimator.
 * - **Interaction:** hovering is debounced by a timer; a press selects a tab (or presses a
 *   component); a press-and-drag reorders tabs.
 * - **Notification:** the "when..." signals report tab and component events.
 */
// TabBarWidget.h

#pragma once

#include "TabBarStyle.h"
#include "ComponentInterface.h"
#include "CustomButton.h"
#include "TitleText.h"
#include "TabAnimator.h"


#include <QWidget>
#include <QIcon>
#include <QVector>
#include <QString>
#include <QPainter>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QEvent>

#include <cstdint>
#include <functional>
#include <memory>
#include <qcolor.h>
#include <qcoreevent.h>
#include <qdatetime.h>
#include <qevent.h>
#include <qfont.h>
#include <qglobal.h>
#include <qicon.h>
#include <qlist.h>
#include <qlogging.h>
#include <qmap.h>
#include <qobject.h>
#include <qpainter.h>
#include <qpicture.h>
#include <qpixmap.h>
#include <qpoint.h>
#include <qsize.h>
#include <qtmetamacros.h>
#include <qvariant.h>
#include <qwindowdefs.h>

#include <vector>

/**
 * @brief Unique, stable identifier of a tab.
 * @details Unlike the index, an id does not change when other tabs are added, removed or moved.
 */
using TabId = std::uint32_t;


constexpr TabId InvalidTabId = std::numeric_limits<TabId>::max();

/**
 * @brief State and visual data of a single tab.
 * @details Tabs are owned by TabBarWidget through std::unique_ptr, so a Tab is movable but
 * not copyable. Raw pointers stored here (components) are not owned by the Tab itself.
    */
    struct Tab
    {
        explicit Tab();

        private:
        
        TabId m_id=InvalidTabId;
        int m_index = -1;
        QRect m_rect;
        bool m_hovered = false;
        bool m_selected = false;
        bool m_animating = false;
        bool m_mouseTracking = true;

        std::unique_ptr<TabAnimator> m_animator;
        QVariant m_data;
        /** @brief Components belonging to this tab only, in layout order (left group first, then right group). */
        // Per-tab components such as icon, title, or custom widgets.
        std::vector<Component*> m_components={};
        
        /** @brief Cached rendering of the tab (see TabBarWidget::renderTabToPixmap()). */
        QPixmap m_tabPix={};
        bool m_dirtyTabPix=false;

        CustomButton* m_tabIcon=nullptr;
        TitleText* m_titleText=nullptr;
        
        public:    

        void initAnimator();
        
        bool isHovered()              const{return m_hovered;}
        bool isSelected()             const{return m_selected;}
        bool isAnimating()            const{return m_animating;}
        bool hasMouseTracking()       const{return m_mouseTracking;}
        bool isDirty()                const{return m_dirtyTabPix;}
        TabId getId()                 const{return m_id;}
        int getIndex()                const{return m_index;}
        CustomButton* getTabIcon()    const{return m_tabIcon;}
        TitleText* getTitleText()     const{return m_titleText;}
        const QRect& getRect()        const{return m_rect;}
        const QVariant& getData()     const{return m_data;}
        const QPixmap& getTabPixMap() const{return m_tabPix;}

        TabAnimator* getAnimator()    {return m_animator.get();}

        std::vector<Component*>& getComponents() {return m_components;}
        
        void setHovered(bool enable=true)        {m_hovered=enable;}
        void setSelected(bool enable=true)       {m_selected=enable;}
        void setAnimating(bool enable=true)      {m_animating=enable;}
        void setMouseTracking(bool enable=true)  {m_mouseTracking=enable;}
        void setTabPixMap(const QPixmap& pix)    {m_tabPix=pix;}
        void setDirty(bool dirty=false)          {m_dirtyTabPix=dirty;}


        void setId(TabId id)                     {m_id=id;}
        void setIndex(int index)                 {m_index=index;}
        void setRect(const QRect& rect)          {m_rect=rect;}
        void setData(const QVariant& data)       {m_data=data;}
        void setTitleText(TitleText* ttext)      {m_titleText=ttext;}        
        void setTabIcon(CustomButton* btn)       {m_tabIcon=btn;}

        void clearAnimator()                     {m_animator.reset();}
        void setComponents(const std::vector<Component*>& list){m_components = list;}

    };


struct ScrollButtonStyle{
    public:
    QColor scrollButtonNormal=QColor("#beb1ba");
    QColor scrollButtonHover=QColor("#beb1ba");
    QColor scrollButtonPress=QColor("#ffa6e1");
    QColor scrollButton=scrollButtonNormal;

};


struct ScrollButton{
  private:

    QRect m_rect=QRect(0,0,10,40);
    int m_height=45;
    int m_defaultWidth=7;
    int m_hoverWidth=15;
    int m_currentWidth=m_defaultWidth;
    bool m_visible=false;
    bool m_pressed=false;
    bool m_mouseOver=false;
    bool m_animating=false;
    std::unique_ptr<TabAnimator> m_animator;
    ScrollButtonStyle m_style;

    public:
    
    bool isVisible()                    const {return m_visible;}
    bool isPressed()                    const {return m_pressed;}
    bool isMouseOver()                  const {return m_mouseOver;}
    int getHeight()                     const {return m_height;}
    int getDefultWidth()                const {return m_defaultWidth;}
    int getCurrentWidth()               const {return m_currentWidth;}
    int getHoverWidth()                 const {return m_hoverWidth;}
    const QRect& getRect()              const {return m_rect;} 
    TabAnimator* getAnimator()          const {return m_animator.get();}
    ScrollButtonStyle getStyle()        const {return m_style;}
    
    void setX(int x)                                {m_rect.moveLeft(x);}
    void setY(int y)                                {m_rect.moveTop(y);}
    void setHoverWitdh(int w)                       {m_hoverWidth=w;}
    void setDefaultWidth(int w)                     {m_defaultWidth=w;}
    void setRect(const QRect& rect)                 {m_rect=rect;}
    void setStyle(const ScrollButtonStyle& style)   {m_style=style;}

    void setPressed(bool enable){
        m_pressed=enable;
        if(enable){
            m_style.scrollButton=m_style.scrollButtonPress;
        }else{
            m_style.scrollButton=m_style.scrollButtonNormal;
        }
    }
    
    void setVisible(bool enable){
        m_visible=enable;
        m_style.scrollButton=m_style.scrollButtonNormal;
        
    }

    void setMouseOver(bool enable){
        m_mouseOver=enable;
        if(enable){
            m_style.scrollButton=m_style.scrollButtonHover;
        }else {
            m_style.scrollButton=m_style.scrollButtonNormal;
        }
    }

    void setCurrentWidth(int w){
        auto rect = getRect();
        rect.setWidth(w);
        setRect(rect);
        m_currentWidth=w;
    }

        
    void clearAnimator(){
        if (!m_animator)return;
        getAnimator()->stop();
        m_animator.reset();
    }

    void initAnimator();
};


#define DECLARE_COMPONENT_TYPE(name) const ComponentType name = TabBarWidget::initComponentType()



/**
 * @brief Browser-style tab bar with animated, scrollable and reorderable tabs.
 * @details Typical usage:
 * @code
 * auto* bar = new TabBarWidget(parent);
 * bar->setTabCloseble(true);
 * TabId id = bar->addTab("Main", QIcon(":/icons/main.png"));
 * bar->setTabSelected(id);
 * connect(bar, &TabBarWidget::whenTabSelected, this, &MyWindow::onTabSelected);
 * @endcode
 * Tabs are addressed by TabId, not by index.
 */
class TabBarWidget : public QWidget
{
    Q_OBJECT

public:    
    explicit TabBarWidget(QWidget *parent = nullptr);

    /**
     * @brief Creates a tab and appends it at the end.
     * @details The tab gets a title component and, when @p icon is not null, an 18x18 icon
     * button. Both are aligned left and always visible. The new tab is not selected.
     * @param title Text shown in the tab.
     * @param icon Optional icon. Without one the tab has no icon component, so setTabIcon()
     * has nothing to change for it.
     * @return Id of the new tab.
     */
    std::unique_ptr<Tab> createTab(const QString &title, const QIcon &icon = {});

    void addTab(std::unique_ptr<Tab> tab);
    /**
     * @brief Inserts an already built tab at the given position.
     * @note Not implemented yet - the function currently does nothing.
     * @param tab Tab to insert; ownership is transferred to the tab bar.
     * @param index Target position in the tab list.
     */
    void insertTab(std::unique_ptr<Tab> tab,int index);

    /**
     * @brief Removes a tab and updates the layout.
     * @details If the tab was selected or hovered those states are cleared (no other tab is
     * selected automatically). Following tabs are re-indexed and the visible layout is adjusted.
     * @param id Id of the tab to remove; must refer to an existing tab.
     */
    void removeTab(TabId id);

    /**
     * @brief Tells whether an id is anything other than InvalidTabId.
     * @details Only compares against the sentinel; it does not check that a tab with this id exists.
     * @param id Id to test.
     * @return true if @p id differs from InvalidTabId.
     */
    bool isValidTabId(TabId id);
    
    /**
     * @brief Fully refreshes a tab: component visibility, size, cached pixmap, layout and repaint with animation.
     * @param id Id of the tab to refresh.
     */
    void updateTab(TabId id);
    /**
     * @overload
     * @param tab Reference to the tab to refresh.
     */
    void updateTab(Tab& tab);

    void updateTabBar();

    /**
     * @brief Selects a tab without emitting whenTabSelected().
     * @details Does nothing if the tab is already selected. Otherwise the hover state of the tab
     * and the previous selection are cleared. With @p update_paint the tab is also scrolled into
     * view, a running animation is stopped, component visibility and size are updated and the
     * width change is animated.
     * @param id Id of the tab to select.
     * @param update_paint If false only the state flags change (no scrolling, resizing or animation).
     */
    void setTabSelected(TabId id,bool update_paint=true);

    /**
     * @brief Marks a tab as hovered without emitting whenTabHovered().
     * @details Does nothing if the tab is already hovered. The previous hover is cleared. The
     * selected tab never becomes hovered. The cursor changes to a pointing hand.
     * @param id Id of the tab to hover.
     * @param update_paint If true the hover width change is animated.
     */
    void setTabHovered(TabId id,bool update_paint=true);

    /**
     * @brief Enables the shared close button.
     * @details On the first call with @p enable == true a CustomButton with the style's standard
     * close icon is created (right side, visible on hover or selection) and added to the shared
     * components. Passing false has no effect.
     * @param enable true to enable the close button.
     */
    void setTabCloseble(bool enable=true);

    void setCloseButtonIcon(const QIcon& icon);
    void setTabFont(const QFont& font);
    void setTabTitle(TabId id,const QString& title);

    /**
     * @brief Changes the icon of a tab.
     * @details Does nothing if the tab was created without an icon.
     * @param id Id of the tab.
     * @param icon New icon.
     */
    void setTabIcon(TabId id,const QIcon& icon);

    /**
     * @brief Stores a rectangle for a tab and recomputes its size.
     * @details Tab width and height are recalculated by updateTabSize(), so in practice only the
     * x position of @p rect is kept.
     * @param id Id of the tab.
     * @param rect Requested rectangle in widget coordinates.
     */
    void setTabRect(TabId id,const QRect& rect);

    /**
     * @brief Adds a component to one tab.
     * @details The component is inserted after the last component that is not right-aligned, so
     * it stays in front of the right-aligned group. Its side is set to @p side. The tab bar does
     * not take QObject ownership of the component.
     * @param id Id of the tab.
     * @param component Component to add; must not be null.
     * @param side Side of the tab the component is aligned to.
     */
    void setTabComponent(TabId id,Component *component,ComponentSide side=ComponentSide::Right);

    /**
     * @brief Adds a component that is used by every tab (for example the close button).
     * @details A Left component is inserted after the existing left components, any other side
     * is appended at the end. Whether it is visible on a tab depends on its Visibility.
     * @param component Component to share; must not be null.
     * @param side Side of the tab the component is aligned to.
     */
    void setSharedTabComponent(Component *component,ComponentSide side=ComponentSide::Right);

    void setTabData(TabId id, const QVariant& data);
    /**
     * @brief Applies a new style (colors, metrics, borders, font) and re-lays out the bar.
     * @details The style is stored in a static member and therefore shared by all instances.
     * @param style New style.
     */ 

    void setTabBarStyle(const TabBarStyle& style);
    void setCloseButtonType(ComponentType type);

    /**
     * @brief Removes the hover state from the hovered tab.
     * @details The tab is animated back to its normal width and whenTabHovereLeave() is emitted.
     * Does nothing if no tab is hovered.
     */
    void clearHoveredTab();

    /**
     * @brief Deselects the selected tab (animated back to its normal width). No signal is emitted.
     * @details Does nothing if no tab is selected.
     */
    void clearSelectedTab();

    int count();
    int getIndexById(TabId id);
    TabId getIdByIndex(int index)const;
    QRect getTabRect(TabId id);    
    QIcon getTabIcon(TabId id);
    QString getTabTitle(TabId id);
    QFont getTabFont()const;

    TabId getSelectedTabId()const;
    TabId getHoveredTabId()const;
    
    /**
     * @brief Looks up a tab by id.
     * @param id Id of the tab.
     * @return Pointer to the Tab (owned by the tab bar), or nullptr if there is no such tab.
     */
    Tab* getTabById(TabId id);
    Tab* getTabByIndex(int index);
    Tab* getSelectedTab();

    /**
     * @brief Hands out a new, unique ComponentType id.
     * @details Ids come from a static counter that starts above 20, so user-defined component
     * types do not collide with the built-in ones (close button, icon, title).
     * @return A previously unused ComponentType.
     */
    static ComponentType initComponentType();

    /**
     * @brief Finds a component of a given type among a tab's own components.
     * @details Shared components are not searched.
     * @param tab_id Id of the tab.
     * @param component_type Type id to look for.
     * @return First matching component, or nullptr if the tab or component does not exist.
     */
    Component* getTabComponentByComponentType(TabId tab_id,ComponentType component_type);
    CustomButton* getCloseButton();
    
    ComponentType getCloseButtonType()const ;
    ComponentType getTitleTextType()const ;
    ComponentType getTabIconButtonType()const ;

    const QVariant& getTabData(TabId id);
    const TabBarStyle& getTabBarStyle();
    
    bool isTabSelected(TabId tab_id);
    bool isTabHovered(TabId tab_id);

    void jumpOnFirstTab();
    void jumpOnLastTab();


protected:
    void paintEvent(QPaintEvent *event) override;
    /**
     * @brief Tracks the mouse.
     * @details While the left button is held and the pointer moved more than DragThreshold
     * pixels, the selected tab is dragged; otherwise the hover debounce timer is restarted.
     */
    void mouseMoveEvent(QMouseEvent *event) override;

    /**
     * @brief Handles presses on tabs and components.
     * @details Pressing a clickable component toggles it and emits whenComponentPressed().
     * Pressing elsewhere on a tab selects it (whenTabSelected()) and, for the left button,
     * prepares a possible drag.
     */
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;


private:
    /**
     * @brief Paints one tab (background, components, border) according to its state.
     * @details Hover has priority over selected; otherwise the normal colors are used. Called
     * with the tab positioned at x = 0 by renderTabToPixmap().
     * @param p Painter to draw with.
     * @param tab Tab to paint.
     */
    void paintTab(QPainter &p,  Tab &tab);
    void paintSelectedTab(QPainter &p, const QRect &rect);
    void paintHoveredTab(QPainter &p, const QRect &rect);
    void paintBgTab(QPainter &p, const QRect &rect);
    /**
     * @brief Places and paints the visible components of a tab.
     * @details Left components are placed from the left edge going right, right components from
     * the right edge going left, each separated by the style's horizontal padding and centered
     * vertically. Per-tab components are processed first, then shared ones. Hidden components
     * are skipped; Center/Top/Bottom components are not placed.
     * @param p Painter to draw with.
     * @param tab Tab whose components are painted.
     * @param v Visibility context of the state being painted (not used for filtering at the moment).
     */
    void paintTabComponents(QPainter &p,Tab& tab,Visibility v);
    void paintTabBorder(QPainter&p,const QRect &rect,const QColor &color);
    void paintScrollButton(QPainter&p);


    /**
     * @brief Renders a tab into its cached pixmap (Tab::tabPix).
     * @param tabId Id of the tab to render.
     */
    void renderTabToPixmap(TabId tabId);

    //void drawText(QPainter &p,const Tab &tab);
    void scrollTabs(int direction);

    /**
     * @brief Finds the tab under a horizontal position.
     * @details Binary search over the visible tabs; gaps between tabs count as "no tab".
     * @param mouseX X position in widget coordinates.
     * @return Id of the tab at @p mouseX, or InvalidTabId.
     */
    TabId tabHitTest(int mouseX) const;
    
    /**
     * @brief Finds the clickable component under the mouse inside a tab.
     * @details Only hovered or selected, non-animating tabs are tested. Shared components are
     * checked before the tab's own components.
     * @param mousePose Mouse position in widget coordinates.
     * @param tab_id Id of the tab to test.
     * @return The component under the pointer, or nullptr.
     */
    Component* tabComponentsHitTest(QPoint mousePose,TabId tab_id);
    

    /**
     * @brief Recomputes the position of the visible tabs and the first/last visible indexes.
     * @details Called after every change that can move or resize tabs, including scrolling.
     */
    void layoutVisibleTabsOnly();

    /**
     * @brief Keeps the visible layout anchored when a tab at or before the first visible tab changes width.
     * @param source_tab_index Index of the tab whose width changed.
     * @param diff_value Width difference in pixels (old width minus new width).
     */
    void adjustVisibleLayoutOnTabSizeChange(int source_tab_index,int diff_value=0);

    /**
     * @brief Recomputes the width of a tab from its visible components and padding.
     * @param tab Tab to update.
     */
    void updateTabSize(Tab& tab);
    /**
     * @overload
     * @param id Tab to update.
     */
     void updateTabSize(TabId id);

    void updateVisibleTabSizes(int start_index = -1);

    void updateComponentRect(Component* component,QRect& tab_rect);

    /**
     * @brief Shows or hides the tab's and the shared components according to their Visibility.
     * @details Uses the tab's current hovered/selected flags. Manual per-tab components are left untouched.
     * @param tab_id Id of the tab.
     * @return The components that are visible afterwards (those that were shown by this call).
     */
    QList<Component*> updateComponentShowOrHideState(TabId tab_id);

    /** @brief Handles dragging: detaches the selected tab, auto-scrolls near the edges and updates the drop indicator. */
    void processTabMove();

    /** @brief Ends a drag by re-inserting the moving tab at the indicated position (or its old position). */
    void placeMovingTab();


    void processTabLeave();
    void processTabEnter(TabId id); 
    void processComponentLeave(TabId tab_id);   
    void processComponentEnter(Component* component,TabId tab_id);

    
    /**
     * @brief Selects a tab and emits whenTabSelected().
     * @param id Id of the tab to select.
     * @param update_paint Accepted for symmetry with setTabSelected(); currently not forwarded.
     */
    void setTabSelectedAndNotify(TabId id,bool update_paint=true);
    void setTabHoveredAndNotify(TabId id,bool update_paint=true);
    void updateTabIndexes(int from=0);

    /**
     * @brief Scrolls the strip so the given tab becomes visible.
     * @param tab Tab that was just selected.
     */
    void adjustTabScrollOnTabSelection(Tab& tab);
    void autoTabScrollWhenTabMoving();



    void animateTab(Tab& tab,int current_w,int target_w,
        void (TabBarWidget::*onFinishSlot)(AnimationValues&,TabAnimator*),
        int step=AnimConsts::AnimationStepLow);

    void animateTab(Tab& tab,int current_w,int target_w,
        std::function<void(AnimationValues&,TabAnimator*)>onFinishSlot,
        int step=AnimConsts::AnimationStepLow);
    

    void stopAnimateIfTabAnimating(Tab& tab);
    
    void onRemoveAnimationFinish(AnimationValues& val,TabAnimator* animator);
    void removeTabPermenent(Tab& tab,int tab_width);

    void animateScrollButtonShow(bool hover=false,ScrollButton *scrollBtn=nullptr);
    void animateScrollButtonHide(bool hover=false,ScrollButton *scrollBtn=nullptr);


public slots:
    void processMouseMove();
    void onCloseButtonPressed(TabId tabId,Component* button);
    void onCloseButtonHovered(TabId tabId,Component* button);
    void onCloseButtonHoverLeaved(TabId tabId,Component* button);
    void onComponentMouseEnter(TabId id,Component* component);
    void onComponentPressed(TabId id,Component* component);
    void onComponentMouseLeave(TabId id,Component* component);
    void onAnimationSteps(AnimationValues& val,TabAnimator* animator);
    void onAnimationFinish(AnimationValues& val,TabAnimator* animator);   
    void showAndAnimateScrollButtons(); 
    
signals:

    /**
     * @brief Emitted when a tab becomes hovered (not emitted for the selected tab).
     * @param id Id of the hovered tab.
     * @param tabbar The emitting tab bar.
     */
    void whenTabHovered(TabId id,TabBarWidget* tabbar);
    void whenTabHovereLeave(TabId id,TabBarWidget* tabbar);
    void whenTabSelected(TabId id,TabBarWidget* tabbar);

    void whenCloseButtonMouseEnter(TabId tabId,CustomButton* btn);
    void whenCloseButtonPressed(TabId tabId,CustomButton* button);
    void whenCloseButtonMouseLeave(TabId tabId,CustomButton* button);

    void whenComponentMouseEnter(TabBarWidget* tabbar,TabId tabId,Component* component);
    void whenComponentPressed(TabBarWidget* tabbar,TabId tabId,Component* component);
    void whenComponentMouseLeave(TabBarWidget* tabbar,TabId tabId,Component* component);


private:
    static constexpr int AutoScrollEdgeWidth = 30;
    static constexpr int TimerInterval60FPS = 16;
    static constexpr int TimerInterval30FPS = 32;
    static constexpr int DragThreshold = 10;
    static constexpr int ScrollAmount = 20;
    static constexpr int AutoScrollAmount = 5;
    static constexpr int DirectionLeft=-1;
    static constexpr int DirectionRight=1;
    static constexpr int DirectionNone=0;

    static constexpr int ViewPortLeft=0;

    static constexpr int MouseMoveInterval=50;

private:

    std::vector<std::unique_ptr<Tab>> m_tabs;
    QHash<TabId, Tab*> m_tabs_hash;
    
    // Components shared across all tabs, usually only visible on hover/selection.
    std::vector<Component*> m_sharedTabComponents;
    
    QTimer* m_debouncerMouseMove=nullptr;

    CustomButton* m_closeButton=nullptr;

    Component* m_mouseOveredComponent=nullptr;  
    
    Tab *m_selectedTab = nullptr;
    Tab *m_hoveredTab = nullptr;
    Tab *m_dirtyTab = nullptr;

    /** Style (colors, metrics, borders, font); static, so shared by all instances. */
    static TabBarStyle m_style;

    ScrollButton m_leftScrollBtn;
    ScrollButton m_rightScrollBtn;
    

    /** Tab detached from m_tabs while it is being dragged; nullptr when no drag is in progress. */
    std::unique_ptr<Tab> m_movingTab=nullptr;    

    bool m_isMouseLeftPressed=false;
    QPoint m_mouseLeftPressedPos=QPoint();
    TabId m_nextId = 100;

    static ComponentType m_nextComponentType;
    QTimer* m_autoTabScrollTimer=nullptr;
    QTimer* m_scrollButtonDebouncer= nullptr;

    int m_direction=DirectionNone;

    /** Index of the first tab in the viewport; -1 when there are no tabs. */
    int m_firtsVisibleTabIndex = -1;
    int m_lastVisibleTabIndex = -1;

    int m_viewPortRight;
    int m_scrollOffset = 0;
    
    int m_scrollAmount = ScrollAmount;
    int m_autoScrollAmount = AutoScrollAmount;
    /** Signed pixel delta of the scroll step being applied by layoutVisibleTabsOnly(); 0 otherwise. */
    int m_scrollValue = 0;

    bool m_needScrolling=false;

    QPoint m_mousePos=QPoint();
    QRect m_tabPlaceIndicatorRect=QRect();
    QColor m_indicatorColor;
    /** Index at which the dragged tab will be re-inserted; -1 until a drop position is chosen. */
    int m_movingTabPlaceIndex=-1 ;

    /** Default items of each tab */
    ComponentType m_CloseButtonType;
    ComponentType m_TabIconType;
    ComponentType m_TitleTextType;
};