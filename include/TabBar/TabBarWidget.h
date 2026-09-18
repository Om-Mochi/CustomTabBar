// TabBarWidget.h

#pragma once

#include "TabBar/TabComponents.h"
#include "TabBarStyle.h"
#include "TabBar/TabComponents.h"

#include "CustomButton.h"
#include "TitleText.h"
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
#include <qmap.h>
#include <qobject.h>
#include <qpainter.h>
#include <qpoint.h>
#include <qsize.h>
#include <qtimer.h>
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
    
    QVariant data;
    // Per-tab components such as icon, title, or custom widgets.
    std::vector<TabComponents*> components_list;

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
    void setTabCloseble(bool enable=true);
    void setCloseButtonIcon(const QIcon& icon);

    void setTabFont(const QFont& font);
    void setTabTitle(TabId id,const QString& title);
    void setTabIcon(TabId id,const QIcon& icon);
    void setTabRect(TabId id,const QRect& rect);

    void setTabComponent(TabId id,TabComponents *component,ComponentSide side=ComponentSide::Right);
    void setSharedTabComponent(TabComponents *component,ComponentSide side=ComponentSide::Right);
    void setTabData(TabId id, const QVariant& data);
    void setTabBarStyle(TabBarStyle& style);
    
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

    ComponentType initComponentType();
    TabComponents* getTabComponentByComponentType(TabId tab_id,ComponentType component_type);

    CustomButton* getCloseButton();
    QVariant getTabData(TabId id);

    TabBarStyle getTabBarStyle();
    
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

    
    TabId tabHitTest(int mouseX) const;
    
    TabComponents* tabComponentsHitTest(QPoint mousePose,TabId tab_id);
    
    void layoutTabs(int start_index=-1);
    void layoutVisibleTabsOnly();
    void findAndSetFirstVisibleTab(Tab& cur_tab);
    void adjustVisibleLayoutForTabSizeChange(int source_tab_index,int diff_value=0);

    void updateTabSize(Tab& tab);
    void updateVisibleTabSizes(int start_index = -1);

    void updateComponentRect(TabComponents* component,QRect& tab_rect);
    void updateComponentShowOrHideState(TabId tab_id);
    void processTabMove();
    void placeMovingTab();

    void setTabSelectedAndNotify(TabId id,bool update_paint=true);
    void setTabHoveredAndNotify(TabId id,bool update_paint=true);
    void updateTabIndexes();
    void adjustTabScrollOnTabSelection(Tab& tab);
    void autoTabScrollWhenTabMoving();

public slots:
    void processMouseMove();
    void onCloseButtonPressed(TabId tabId,TabComponents* button);
    void onCloseButtonHovered(TabId tabId,TabComponents* button);
    void onCloseButtonHoverLeaved(TabId tabId,TabComponents* button);
    
    
signals:
    void whenTabHovered(TabId id,TabBarWidget* tabbar);
    void whenTabHovereLeave(TabId id,TabBarWidget* tabbar);
    void whenTabSelected(TabId id,TabBarWidget* tabbar);

    void whenCloseButtonMouseEnter(TabId tabId,CustomButton* btn);
    void whenCloseButtonPressed(TabId tabId,CustomButton* button);
    void whenCloseButtonMouseLeave(TabId tabId,CustomButton* button);


private:
    static constexpr int AutoScrollEdgeWidth = 30;
    static constexpr int AutoScrollInterval = 8;
    static constexpr int DragThreshold = 10;
    static constexpr int ScrollAmount = 20;

    static constexpr int DirectionLeft=-1;
    static constexpr int DirectionRight=1;
    static constexpr int DirectionNone=0;

    static constexpr int ViewPortLeft=0;
            


private:

    std::vector<std::unique_ptr<Tab>> m_tabs;
    QHash<TabId, Tab*> m_tabs_hash;

    //std::vector<CustomButton*> m_customButtonsOnLeft;
    //std::vector<CustomButton*> m_customButtonsOnRight;
    // Components shared across all tabs, usually only visible on hover/selection.
    std::vector<TabComponents*> m_sharedTabComponents;

  
    QTimer* m_debouncerMouseMove=nullptr;
    
    CustomButton* m_closeButton=nullptr;

    TabComponents* m_mouseOveredComponent=nullptr;  
    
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
    ComponentType m_nextComponentType = 0;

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
