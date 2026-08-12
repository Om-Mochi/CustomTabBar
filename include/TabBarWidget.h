// TabBarWidget.h

#pragma once

#include "TabBarStyle.h"
#include "TabComponents.h"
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
#include <qicon.h>
#include <qmap.h>
#include <qobject.h>
#include <qpainter.h>
#include <qpoint.h>
#include <qsize.h>
#include <qtmetamacros.h>
#include <qwindowdefs.h>

#include <CustomButton.h>
#include <utility>
#include <vector>


struct Tab
{
    int id = -1;
    int index= -1;
    QString title;
    QIcon icon;
    QRect rect;

    bool hovered = false;
    bool selected = false;

    std::vector<TabComponents*> components_list;

};

class TabBarWidget : public QWidget
{
    Q_OBJECT

public:
    explicit TabBarWidget(QWidget *parent = nullptr);

    int addTab(const QString &title, const QIcon &icon = {});
    
    void insertTab(std::unique_ptr<Tab> tab,int index);

    void removeTab(int id);
    void limitedPaint(int start_index=-1);
    bool isValidTabId(int id);

    void updateTabSize(Tab& tab);

//setters    
public:

    void setSelectedTab(int id);
    void setHoveredTab(int id);
    void setTabCloseble(bool f=true);
    void setTabFont(QFont font);
    
    void setTabComponent(TabComponents *btn,ComponentSide side=ComponentSide::Right,Tab* tab=nullptr);
    void setSharedTabComponent(TabComponents *btn,ComponentSide side=ComponentSide::Right);

    //getters
public:

    Tab* getTabById(int id);
    Tab* getSelectedTab();
    CustomButton* getCloseButton();
    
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
    int tabHitTest(int mouseX) const;
    TabComponents* tabComponentsHitTest(QPoint mousePose,int tab_index) ;

    void processTabMove();
    void placeMovingTab();


public slots:
    void processMouseMove();
    void onCloseButtonPressed(int tabId,CustomButton& button);
    void onCloseButtonHovered(int tabId,CustomButton& button);
    void onCloseButtonHoverLeaved(int tabId,CustomButton& button);
    
    
signals:
    void whenTabHovered(int id);
    void whenTabSelected(int id);
    void whenCloseButttonHoverd(int tabId,CustomButton& btn);
    void whenCloseButtonPressed(int tabId,CustomButton& button);
    void whenCloseButtonHoverLeav(int tabId,CustomButton& button);

private:

    std::vector<std::unique_ptr<Tab>> m_tabs;
    QHash<int, Tab*> m_tabs_hash;

    //std::vector<CustomButton*> m_customButtonsOnLeft;
    //std::vector<CustomButton*> m_customButtonsOnRight;
    std::vector<TabComponents*> m_sharedTabComponents;

  
    QTimer* m_debouncerMouseMove=nullptr;
    CustomButton* m_closeButton=nullptr;
    TabComponents* m_mouseOveredComponent=nullptr;
    QRect dirtyTabRect;
    Tab *m_selectedTab = nullptr;
    Tab *m_hoveredTab = nullptr;
    Tab *m_dirtyTab = nullptr;
    std::unique_ptr<Tab> m_movingTab=nullptr;    

    bool m_isMouseLeftPressed=false;
    QPoint m_mouseLeftPressedPos=QPoint();

    int m_paintedSpace=-1;

    int m_firtsVisibleTabIndex = -1;
    int m_lastVisibleTabIndex = -1;

    int m_viewPortX = 0;
    int m_viewPortEndX;
    int m_nextId = 0;
    int m_scrollOffset = 0;
    int m_targetIndex = -1;

    int m_prevTabHitTestId=-1;
    
    int m_scrollAmount = 20;
    QPoint m_mousePos=QPoint();

    QRect m_tabPlaceIndicatorRect=QRect();

    int m_movingTabPlaceIndex=-1 ;

};