// TabBarWidget.h

#pragma once

#include "TabBar/TabBarStyle.h"
#include "TabBar/CustomButton.h"
#include "TabBar/TabComponents.h"
#include "TabBar/TitleText.h"
#include <QWidget>
#include <QIcon>
#include <QVector>
#include <QString>
#include <QPainter>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QEvent>
#include <atomic>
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
#include <qtmetamacros.h>
#include <qwindowdefs.h>


#include <utility>
#include <vector>

using TabId = std::uint32_t;

constexpr TabId InvalidTabId = std::numeric_limits<TabId>::max();

struct Tab
{
    // Stable id used by the public API; index changes when tabs are reordered.
    TabId id=InvalidTabId;
    int index = -1;


    // Cached geometry for hit testing and painting.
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

    // Recompute a tab's width from its visible components and current style.

    void updateTabPaint(TabId id);

//setters    
public:

    void setSelectedTab(TabId id,bool update_paint=true);
    void setHoveredTab(TabId id,bool update_paint=true);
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



    CustomButton* getCloseButton();
    QVariant getTabData(TabId id);
    static TabBarStyle m_style;
    
protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void resizeEvent(QResizeEvent *event) override; 


private:
    void paintSelectedTab(QPainter &p, const QRect &rect);
    void paintHoveredTab(QPainter &p, const QRect &rect);
    void paintBgTab(QPainter &p, const QRect &rect);
    void paintTabComponents(QPainter &p,Tab& tab,Visibility v);
    void paintTabBorder(QPainter&p,const QRect &rect,QColor &color);
    //void drawText(QPainter &p,const Tab &tab);

    void layoutTabs(int start_index=-1);
    void paintTab(QPainter &p,  Tab &tab);

    TabId tabHitTest(int mouseX) const;
    
    TabComponents* tabComponentsHitTest(QPoint mousePose,TabId tab_id);
    void updateTabSize(Tab& tab);
    void updateVisibleTabSizes(int start_index = -1);

    void updateComponentRect(TabComponents* component,QRect& tab_rect);

    void processTabMove();
    void placeMovingTab();

    void setSelectedTabAndNotify(TabId id,bool update_paint=true);
    void setHoveredTabAndNotify(TabId id,bool update_paint=true);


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
    
    

    std::unique_ptr<Tab> m_movingTab=nullptr;    

    bool m_isMouseLeftPressed=false;
    QPoint m_mouseLeftPressedPos=QPoint();
    TabId m_nextId = 100;

    int m_paintedSpace=-1;

    int m_firtsVisibleTabIndex = -1;
    int m_lastVisibleTabIndex = -1;

    int m_viewPortX = 0;
    int m_viewPortEndX;
    int m_scrollOffset = 0;
    int m_targetIndex = -1;

    int m_prevTabHitTestId=-1;
    
    int m_scrollAmount = 20;
    QPoint m_mousePos=QPoint();

    QRect m_tabPlaceIndicatorRect=QRect();

    int m_movingTabPlaceIndex=-1 ;

};
