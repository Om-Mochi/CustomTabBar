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
#include <memory>
#include <qcolor.h>
#include <qcoreevent.h>
#include <qevent.h>
#include <qfont.h>
#include <qglobal.h>
#include <qicon.h>
#include <qlist.h>
#include <qmap.h>
#include <qobject.h>
#include <qpainter.h>
#include <qpicture.h>
#include <qpoint.h>
#include <qsize.h>
#include <qtmetamacros.h>
#include <qwindowdefs.h>


#include <utility>
#include <vector>

using TabId = std::uint32_t;

constexpr TabId InvalidTabId = std::numeric_limits<TabId>::max();

struct Tab
{
    TabId id=InvalidTabId;
    int index = -1;

    QRect rect;

    bool hovered = false;
    bool selected = false;
    bool animating = false;

    std::unique_ptr<TabAnimator> animator;

    QVariant data;
    // Per-tab components such as icon, title, or custom widgets.
    std::vector<Component*> components_list;

    QPixmap tabPix;

    CustomButton* tabIcon=nullptr;
    TitleText* titleText=nullptr;


};


class TabBarWidget : public QWidget
{
    Q_OBJECT

public:
    explicit TabBarWidget(QWidget *parent = nullptr);

    TabId addTab(const QString &title, const QIcon &icon = {});
    
    void insertTab(std::unique_ptr<Tab> tab,int index);

    void removeTab(TabId id);
    //void limitedPaint(int start_index=-1);
    bool isValidTabId(TabId id);

    void updateTabPaint(TabId id);

//setters    
public:

    void setTabSelected(TabId id,bool update_paint=true);
    void setTabHovered(TabId id,bool update_paint=true);
    void clearHoveredTab();
    void clearSelectedTab();
    void setTabCloseble(bool enable=true);
    void setCloseButtonIcon(const QIcon& icon);

    void setTabFont(const QFont& font);
    void setTabTitle(TabId id,const QString& title);
    void setTabIcon(TabId id,const QIcon& icon);
    void setTabRect(TabId id,const QRect& rect);

    void setTabComponent(TabId id,Component *component,ComponentSide side=ComponentSide::Right);
    void setSharedTabComponent(Component *component,ComponentSide side=ComponentSide::Right);
    void setTabData(TabId id, const QVariant& data);
    void setTabBarStyle(TabBarStyle& style);
    void setCloseButtonType(ComponentType type);
//getters
public:
    
    int count();

    int getIndexById(TabId id);
    TabId getIdByIndex(int index);
    QRect getTabRect(TabId id);
    
    QIcon getTabIcon(TabId id);
    QString getTabTitle(TabId id);

    QFont getTabFont();

    TabId getSelectedTabId();
    TabId getHoveredTabId();


    Tab* getTabById(TabId id);
    Tab* getSelectedTab();

    static ComponentType initComponentType();

    Component* getTabComponentByComponentType(TabId tab_id,ComponentType component_type);

    CustomButton* getCloseButton();
    ComponentType getCloseButtonType();
    ComponentType getTitleTextType();
    ComponentType getTabIconButtonType();

    QVariant getTabData(TabId id);

    TabBarStyle getTabBarStyle();
    
    bool isTabSelected(const TabId tab_id);
    bool isTabHovered(const TabId tab_id);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void resizeEvent(QResizeEvent *event) override; 


private:
    void paintTab(QPainter &p,  Tab &tab);
    void paintSelectedTab(QPainter &p, const QRect &rect);
    void paintHoveredTab(QPainter &p, const QRect &rect);
    void paintBgTab(QPainter &p, const QRect &rect);
    void paintTabComponents(QPainter &p,Tab& tab,Visibility v);
    void paintTabBorder(QPainter&p,const QRect &rect,QColor &color);
    //void drawText(QPainter &p,const Tab &tab);
    void scrollTabs(int direction);

    void renderTabToPixmap(TabId tabId);
    
    TabId tabHitTest(int mouseX) const;
    
    Component* tabComponentsHitTest(QPoint mousePose,TabId tab_id);
    
    void layoutTabs(int start_index=-1);
    void layoutVisibleTabsOnly();
    void findAndSetFirstVisibleTab(Tab& cur_tab);
    void adjustVisibleLayoutOnTabSizeChange(int source_tab_index,int diff_value=0);

    void updateTabSize(Tab& tab);
    void updateVisibleTabSizes(int start_index = -1);

    void updateComponentRect(Component* component,QRect& tab_rect);
    QList<Component*> updateComponentShowOrHideState(TabId tab_id);
    void processTabMove();
    void placeMovingTab();

    void processTabLeave();
    void processTabEnter(TabId id); 
    void processComponentLeave(TabId tab_id);   
    void processComponentEnter(Component* component,TabId tab_id);

    
    void setTabSelectedAndNotify(TabId id,bool update_paint=true);
    void setTabHoveredAndNotify(TabId id,bool update_paint=true);
    void updateTabIndexes(int from=0);
    void adjustTabScrollOnTabSelection(Tab& tab);
    void autoTabScrollWhenTabMoving();


    void animateTab(Tab& tab,int current_w,int target_w);
    void onAnimationSteps(AnimationValues& val);
    void onAnimationFinish(AnimationValues& val);    

public slots:
    void processMouseMove();
    void onCloseButtonPressed(TabId tabId,Component* button);
    void onCloseButtonHovered(TabId tabId,Component* button);
    void onCloseButtonHoverLeaved(TabId tabId,Component* button);


    void onComponentMouseEnter(TabId id,Component* component);
    void onComponentPressed(TabId id,Component* component);
    void onComponentMouseLeave(TabId id,Component* component);
    
signals:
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
    static constexpr int AutoScrollInterval = 8;
    static constexpr int DragThreshold = 10;
    static constexpr int ScrollAmount = 20;

    static constexpr int DirectionLeft=-1;
    static constexpr int DirectionRight=1;
    static constexpr int DirectionNone=0;

    static constexpr int ViewPortLeft=0;

    static constexpr int MouseMoveInterval=10;


private:

    std::vector<std::unique_ptr<Tab>> m_tabs;
    QHash<TabId, Tab*> m_tabs_hash;
    


    //std::vector<CustomButton*> m_customButtonsOnLeft;
    //std::vector<CustomButton*> m_customButtonsOnRight;
    // Components shared across all tabs, usually only visible on hover/selection.
    std::vector<Component*> m_sharedTabComponents;

  
    QTimer* m_debouncerMouseMove=nullptr;
    

    CustomButton* m_closeButton=nullptr;

    Component* m_mouseOveredComponent=nullptr;  
    
    QRect dirtyTabRect;

    // Current interaction state.
    Tab *m_selectedTab = nullptr;
    Tab *m_hoveredTab = nullptr;
    Tab *m_dirtyTab = nullptr;

    static TabBarStyle m_style;


    std::unique_ptr<Tab> m_movingTab=nullptr;    

    bool m_isMouseLeftPressed=false;
    QPoint m_mouseLeftPressedPos=QPoint();
    TabId m_nextId = 100;

    static ComponentType m_nextComponentType;
    QTimer* m_autoTabScrollTimer=nullptr;


    int direction=DirectionNone;

    int m_paintedSpace=-1;

    int m_firtsVisibleTabIndex = -1;
    int m_lastVisibleTabIndex = -1;

    int m_viewPortX = 0;
    int m_viewPortRight;
    int m_scrollOffset = 0;
    int m_targetIndex = -1;

    int m_prevTabHitTestId=-1;
    
    int m_scrollAmount = ScrollAmount;
    int m_scrollValue = 0;

    QPoint m_mousePos=QPoint();

    QRect m_tabPlaceIndicatorRect=QRect();
    QColor m_indicatorColor;
    int m_movingTabPlaceIndex=-1 ;

    ComponentType m_CloseButtonType;
    ComponentType m_TabIconType;
    ComponentType m_TitleTextType;


};
