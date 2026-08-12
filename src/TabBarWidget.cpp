#include "TabBarWidget.h"
#include "Debug.hpp"
#include "TabBarStyle.h"
#include "TitleText.h"
#include <CustomButton.h>
#include <TabComponents.h>

#include <QPainter>
#include <QMouseEvent>
#include <QWheelEvent>
#include <algorithm>
#include <asm-generic/errno.h>
#include <iostream>
#include <mutex>
#include <qapplication.h>
#include <qcolor.h>
#include <qdebug.h>
#include <qevent.h>
#include <qfont.h>
#include <qglobal.h>
#include <qicon.h>
#include <qnamespace.h>
#include <qobject.h>
#include <qobjectdefs.h>
#include <qpainter.h>
#include <qpen.h>
#include <qpixmap.h>
#include <qpoint.h>
#include <qregion.h>
#include <qsize.h>
#include <qtmetamacros.h>
#include <qwindowdefs.h>
#include <qstyle.h>
#include <QStyleOptionButton>
#include <QTimer>
#include <thread>
#include <utility>
#include <vector>


TabBarStyle TabBarWidget::m_style=TabBarStyle();


TabBarWidget::TabBarWidget(QWidget *parent)
    : QWidget(parent)
{

    m_viewPortEndX=width();
    setMouseTracking(true);
    setFixedHeight(35);
    
    m_debouncerMouseMove=new QTimer();
    m_debouncerMouseMove->setSingleShot(true);
    m_debouncerMouseMove->setInterval(100);

    connect(m_debouncerMouseMove, &QTimer::timeout,
            this, &TabBarWidget::processMouseMove);
}

void TabBarWidget::onCloseButtonHovered(int tabId,CustomButton& button){
    button.setSize(QSize(22,22));
    auto &tab=m_tabs_hash[tabId];
    updateTabSize(*tab);

    layoutTabs(tab->index);
    update();
}

void TabBarWidget::onCloseButtonHoverLeaved(int tabId,CustomButton& button){
    button.setSize(QSize(18,18));
    auto &tab=m_tabs_hash[tabId];
    updateTabSize(*tab);
    layoutTabs(tab->index);
    update();

}



void TabBarWidget:: onCloseButtonPressed(int tabID,CustomButton& btn){
    emit whenCloseButtonPressed(tabID, btn);
    removeTab(tabID);

}



void TabBarWidget::setTabCloseble(bool f){
    if (f){
        
        //Tab* tab=getSelectedTab();
        
        
        if (!m_closeButton){
            
            
            m_closeButton=new CustomButton();
            m_closeButton->m_icon=QIcon(QApplication::style()->standardIcon(QStyle::SP_TitleBarCloseButton));
            m_closeButton->m_bgColor=QColor();
            m_closeButton->setVisibility(Visibility::HoverAndSelected);
            //setCustomButtons(closeButton,Sides::Right);
            m_closeButton->setComponentSide(ComponentSide::Right);

            //tab->components_list.insert(tab->components_list.end(),m_closeButton);
            m_sharedTabComponents.push_back(m_closeButton);
            m_closeButton->setButtonString("CloseButton");

            connect(m_closeButton, &CustomButton::whenHovered,
                this, &TabBarWidget::onCloseButtonHovered);

            connect(m_closeButton, &CustomButton::whenPressed,
                this, &TabBarWidget::onCloseButtonPressed);

            connect(m_closeButton, &CustomButton::whenHovereLeaved,
                            this, &TabBarWidget::onCloseButtonHoverLeaved);

            }
        /*else {
            components_list.insert(components_list.begin(),m_closeButton);

            if (components_list[components_list.end()]==m_closeButton)
            {
                return;
            }
            
                components_list.insert(components_list.begin(),m_closeButton);

        }*/
    
    }

}

void TabBarWidget::setSharedTabComponent(TabComponents *btn,ComponentSide side){
    m_sharedTabComponents.push_back(btn);
    btn->setComponentSide(side);
}


void TabBarWidget::setTabComponent(TabComponents *compo,ComponentSide side,Tab* tab){
    if (!tab){
        Tab* tab=getSelectedTab();
    }
    
    tab->components_list.push_back(compo);

    compo->setComponentSide(side);

}




void TabBarWidget::setTabFont(QFont font){
    m_style.font=font;
    layoutTabs();
    update();

}

CustomButton* TabBarWidget::getCloseButton(){
    return m_closeButton;
}



Tab* TabBarWidget::getTabById(int id){
    return m_tabs_hash[id];
}


Tab* TabBarWidget::getSelectedTab(){
    return m_selectedTab;
}

bool TabBarWidget::isValidTabId(int id){
    if (id > -1) return true;
    else return false;
}



int TabBarWidget::addTab(const QString &title, const QIcon &icon)
    {

    auto tab = std::make_unique<Tab>();
    int id=m_nextId++;
    tab->id = id;
    //tab->title = title;
    //tab->icon = icon;
    if (!icon.isNull()){

        CustomButton* iconBtn=new CustomButton();
        iconBtn->m_icon=icon;

        iconBtn->setSize(QSize(18,18));
        iconBtn->setBgColor(QColor(62, 68, 81));
        iconBtn->setVisibility(Visibility::Always);
        iconBtn->setComponentSide(ComponentSide::Left);
        tab->components_list.push_back(iconBtn);
        
    }

    TitleText* title_text=new TitleText();
    title_text->setText(title);
    title_text->setVisibility(Visibility::Always);
    title_text->setComponentSide(ComponentSide::Left);
    tab->components_list.push_back(title_text);
    tab->title=title_text->getText();
    
    tab->index = m_tabs.size();   // index after insertion
    m_tabs_hash.insert(id, tab.get());
    updateTabSize(*tab);
    setSelectedTab(tab->id);
    
    m_tabs.push_back(std::move(tab));
    layoutTabs(m_tabs.size() - 1);
    update();
    //limitedPaint(m_tabs.size() - 1);
    
    return id;
} 


void TabBarWidget::insertTab(std::unique_ptr<Tab> tab,int index){

    ///

}


void TabBarWidget::updateTabSize(Tab& tab){
    QRect rect=tab.rect;
    int width=0;

    //width += TabBarStyle::paddingLeftRight;    
    //width += TabBarStyle::iconSize.width();
    //width += TabBarStyle::paddingLeftRight;
    //QFontMetrics fm(TabBarStyle::m_tabFont);
    //width += fm.horizontalAdvance(tab.title);
    //width += TabBarStyle::paddingLeftRight;
    width += m_style.metrics.paddingLeftRight;
      
    for (auto component : tab.components_list)
    {

        if ((tab.selected || tab.hovered) && (component->getVisibility()==Visibility::HoverAndSelected)){
            width += component->getSize().width();
            Debug::warn("Width : ",component->getSize().width());
            width += m_style.metrics.paddingLeftRight;

        }

        else if (tab.selected && (component->getVisibility()==Visibility::Selected)){
            width += component->getSize().width();
            Debug::warn("Width : ",component->getSize().width());
            width += m_style.metrics.paddingLeftRight;
        }

        else if (component->getVisibility()==Visibility::Always){
            width += component->getSize().width();
            Debug::warn("Width : ",component->getSize().width());
            width += m_style.metrics.paddingLeftRight;
        }

    }

    for (auto component: m_sharedTabComponents){
        
        if ((tab.selected || tab.hovered) && (component->getVisibility()==Visibility::HoverAndSelected)){
            width += component->getSize().width();
            Debug::warn("Width : ",component->getSize().width());
            width += m_style.metrics.paddingLeftRight;

        }

        else if (tab.selected && (component->getVisibility()==Visibility::Selected)){
            width += component->getSize().width();
            Debug::warn("Width : ",component->getSize().width());
            width += m_style.metrics.paddingLeftRight;
        }

        else if (component->getVisibility()==Visibility::Always){
            width += component->getSize().width();
            Debug::warn("Width : ",component->getSize().width());
            width += m_style.metrics.paddingLeftRight;
        }
        
    }
    
    
    width += m_style.metrics.paddingLeftRight;        // right padding
    Debug::success(width);
    tab.rect = QRect(rect.x(), 0, width, height());

}



void TabBarWidget::removeTab(int id)
{
    
    auto tabPtr=m_tabs_hash[id];
    int index=tabPtr->index;
    m_tabs.erase(m_tabs.begin() + index);   
    m_tabs_hash.remove(id);
    layoutTabs(index);
    update();
}



void TabBarWidget::layoutTabs(int start_index)
{

    if (m_tabs.empty())
        return;

    if (start_index < 0)
        start_index = 0;

    int x;

    if (start_index == 0)
        x = -m_scrollOffset;
    else{
        auto &tab=m_tabs[start_index-1];
        x = tab->rect.x() + tab-> rect.width();
        
    }
    
    // Loop through remaining items to adjust coordinates sequentially
    
    for (int i = start_index; i < m_tabs.size(); ++i) {
        auto &tab=m_tabs[i];

        if ((x <= 0) && (0 < x + tab->rect.width())){
            m_firtsVisibleTabIndex=i;
        }
        if((x < m_viewPortEndX) && (m_viewPortEndX <= x + tab->rect.width())){
            m_lastVisibleTabIndex=i;

        }
    
        tab->index = i;
        Debug::success("Tab Index Updated : ",tab->index );
        x += m_style.metrics.tabSpacing;
        tab->rect=QRect(x, 0, tab->rect.width() ,this->height());
        x += tab->rect.width();
    }
}



void TabBarWidget::setSelectedTab(int id){
    Tab* tabPtr=getTabById(id);

    if (tabPtr->selected){
        return;
    }
    
    //paintSelectedTab(p,*tabPtr);
    
    if (m_selectedTab){
        
        m_selectedTab->selected=false;
        updateTabSize(*m_selectedTab);
    }
    
    tabPtr->selected=true;
    m_selectedTab=tabPtr;
    update();
    emit whenTabHovered(tabPtr->id);
    
}



void TabBarWidget::setHoveredTab(int id){
    
    Tab* tabPtr=getTabById(id);
    
    if (tabPtr->hovered){
        return;
    }
    
    
    if (m_hoveredTab){
        m_hoveredTab->hovered=false;
        updateTabSize(*m_hoveredTab);
        //update(m_hoveredTab->rect);

    }
    
    if (tabPtr->selected){
        return;
    }

    tabPtr->hovered=true;
    m_hoveredTab=tabPtr;
    updateTabSize(*tabPtr);
    layoutTabs();
    update();
    
    emit whenTabHovered(tabPtr->id);
}


void TabBarWidget::paintEvent(QPaintEvent *event)
{
    QPainter p(this);

    const QRegion &dirtyRegion = event->region();


    for (int i = m_firtsVisibleTabIndex;
        i <= m_lastVisibleTabIndex;
        ++i)
        {
            Tab &tab = *m_tabs[i];
            
            if (!dirtyRegion.intersects(tab.rect))continue;
        
            paintTab(p, tab);
    }

    if (m_movingTab && (!m_tabPlaceIndicatorRect.isNull())){
        //qDebug()<<event->rect();
        p.fillRect(m_tabPlaceIndicatorRect,QColor(190, 98, 82));
        
    }
}



void TabBarWidget::paintTab(QPainter &p,Tab &tab)
{
    QRect rect=tab.rect;
    
    if(tab.hovered)
    {   
        
        p.fillRect(rect,m_style.colors.hover);
        paintTabComponents(p, tab, Visibility::Hover);
        paintTabBorder(p, rect, m_style.colors.hoverBorder);
    }

    else if(tab.selected){

        p.fillRect(rect,m_style.colors.selected);
        paintTabComponents(p, tab, Visibility::Selected);

        paintTabBorder(p, rect, m_style.colors.selectedBorder);
        
    }
    else{

        p.fillRect(rect,m_style.colors.background);
        paintTabComponents(p, tab, Visibility::Always);
        paintTabBorder(p, rect, m_style.colors.border);

    }
    
    //paintCustomButtons(p, rect,Visibility::Always);
    //drawText(p,rect,tab.title);
    //paintTabIcon(p, rect, tab.icon);

}

void TabBarWidget::paintTabBorder(QPainter&p,const QRect &rect,QColor &color){
    
    p.setPen(QPen(color,m_style.metrics.borderThickness));

    if ((m_style.borders & BorderSide::Left) == BorderSide::Left ){
        p.drawLine(rect.topLeft(),rect.bottomLeft());
    }
    if ((m_style.borders & BorderSide::Right) == BorderSide::Right ){
        p.drawLine(rect.topRight(),rect.bottomRight());
            
    }
    if ((m_style.borders & BorderSide::Top) == BorderSide::Top ){
        p.drawLine(rect.topLeft(),rect.topRight());
            
    }
    if ((m_style.borders & BorderSide::Bottom) == BorderSide::Bottom ){
        
        QPoint bl=rect.bottomLeft();
        QPoint br=rect.bottomRight();

        //bl.setX(bl);
        p.drawLine(bl,br);
    
    }

}


void TabBarWidget::paintTabComponents(QPainter &p,Tab& tab,Visibility v){
    QRect &rect=tab.rect;
    
    int x=rect.x();
    int end_x=rect.right();
    int y=0;

    for (int i=0; i < tab.components_list.size();i++){
        TabComponents* components=tab.components_list[i];
        
        ComponentSide side=components->getComponentSide();

        QSize size=components->getSize();

        y=((rect.y()+rect.height())/2)-(size.height() / 2);

        if (side==ComponentSide::Left){
            x += m_style.metrics.paddingLeftRight;
            QRect rect_c=QRect(x,y,size.width(),size.height());
            components->setRect(rect_c);

            
            components->paint(p);
            x += size.width();   
        }

        else if (side==ComponentSide::Right) {
            
            end_x -= m_style.metrics.paddingLeftRight;
            end_x -= size.width();
            
            QRect rect_c=QRect(end_x,y,size.width(),size.height());
            components->setRect(rect_c);
            components->paint(p);

        }
    }
    for (int i=0; i < m_sharedTabComponents.size();i++){
        
        TabComponents* components=m_sharedTabComponents[i];
        qDebug()<<m_sharedTabComponents.size();
        ComponentSide side=components->getComponentSide();

        QSize size=components->getSize();

        y=((rect.y()+rect.height())/2)-(size.height() / 2);

        if (!tab.selected && !tab.hovered){continue;}

        if (side==ComponentSide::Left){
            x += m_style.metrics.paddingLeftRight;
            QRect rect_c=QRect(x,y,size.width(),size.height());
            components->setRect(rect_c);
            components->paint(p);
            x += size.width();
            }

        else if (side==ComponentSide::Right) {
            
            end_x -= m_style.metrics.paddingLeftRight;
            end_x -= size.width();
            
            QRect rect_c=QRect(end_x,y,size.width(),size.height());
            components->setRect(rect_c);
            components->paint(p);

        }
    
    }
}



int TabBarWidget::tabHitTest(int mouseX) const
{
    //tab pos (x or end_x) is already strored in sorted way
    //applied binary search for find Tab using mouseX pos
    int x, end_x ,width;
    int low = 0;
    int high = m_tabs.size() - 1;
    //int prev_i=0;

    while (low <= high) {
        
        int mid = low + (high - low) / 2;

        auto &tab=m_tabs[mid];
        x=tab->rect.x();
        width=tab->rect.width();
        
        end_x = x + width;

        if (x <= mouseX && end_x >= mouseX) {
            return tab->id;
        }

        else if (end_x < mouseX) {
            low = mid + 1;
        }
        else {
            high = mid - 1;
        }
    }
    return -1;
}



TabComponents* TabBarWidget::tabComponentsHitTest(QPoint mousePos,int tab_index) {

    auto &tab=m_tabs_hash[tab_index];
    QRect &rect=tab->rect;
    
    if (!tab->selected && !tab->hovered){
        return nullptr;
    }

    
    for (int i=0; i < tab->components_list.size();i++){
        TabComponents* component=tab->components_list[i];
        
        QRect rect_c=component->getRect();
        
        if (rect_c.contains(mousePos)){
            return component;

        }
    }
    return nullptr;
}

void TabBarWidget::processTabMove()
{
    //qDebug()<<"hjsvdjhvsdfjhvsdfjhvdsfdsfd"<<m_movingTab->id;
    if (m_movingTab){
        

        int id= tabHitTest(m_mousePos.x());
        
        if (! isValidTabId(id))return;
        //under mouse tab
        auto &tab=m_tabs_hash[id];
        QRect& rect=tab->rect;


        int middleX=(rect.x()+rect.right())/2;
        
        QRect indicatore_rect=rect;
        
        if (middleX > m_mousePos.x()){
            indicatore_rect.setX(rect.x()-m_style.metrics.tabSpacing);    
            m_movingTabPlaceIndex=tab->index-1;
        
        }
        else {
            indicatore_rect.setX(rect.right()+m_style.metrics.tabSpacing);    
            m_movingTabPlaceIndex=tab->index+1;
        
        }
        
        indicatore_rect.setWidth(m_style.metrics.tabSpacing);

        if (m_tabPlaceIndicatorRect.x()!=indicatore_rect.x()){
            update();
            m_tabPlaceIndicatorRect=indicatore_rect;            
        }

        update(indicatore_rect);
        
        return;
    }

    //QRect oldRect = m_selectedTab->rect;
    //int deltaX = m_mousePos.x() - m_mouseLeftPressedPos.x();
    //m_mouseLeftPressedPos = m_mousePos;

    //m_selectedTab->rect.moveLeft(m_selectedTab->rect.x() + deltaX);
    
    //m_movingTab=m_selectedTab;
    
    m_movingTab = std::move(m_tabs[m_selectedTab->index]);
    m_tabs.erase(m_tabs.begin()+m_movingTab->index);
    m_tabs_hash.remove(m_movingTab->id);
    layoutTabs();
    m_selectedTab=nullptr;

    update();
    
}

void TabBarWidget::mouseMoveEvent(QMouseEvent *event)
{
    m_mousePos=event->pos();
    
    if (m_isMouseLeftPressed){
        m_debouncerMouseMove->stop();
        processTabMove();

        return;
    }

    m_debouncerMouseMove->start();
}


void TabBarWidget::placeMovingTab(){
    
    if (!m_movingTab){
        return;
    }

    if (m_movingTabPlaceIndex >= 0){

        int id=m_movingTab->id;
        m_tabs.insert(m_tabs.begin() + m_movingTabPlaceIndex,std::move(m_movingTab));

        m_tabs_hash[id] = &* m_tabs[m_movingTabPlaceIndex];        
        m_selectedTab= &* m_tabs[m_movingTabPlaceIndex];

        m_movingTab=nullptr;
        m_tabPlaceIndicatorRect=QRect();
        layoutTabs(m_movingTabPlaceIndex);
        update();
        m_movingTabPlaceIndex=-1;
    }

}

void TabBarWidget::processMouseMove(){

    int id = tabHitTest(m_mousePos.x());

    if (! isValidTabId(id))return;
    
    TabComponents* component=tabComponentsHitTest(m_mousePos,id);
    
    if (component){
        if (component->isMouseOver()){return;}    
            m_mouseOveredComponent=component;
            component->setMouseOver(true);
            component->whenMouseEnter(id,*component);
    }

    else {
        if (m_mouseOveredComponent){
            
            m_mouseOveredComponent->setMouseOver(false);
            m_mouseOveredComponent->whenMouseLeave(id, *m_mouseOveredComponent);
            m_mouseOveredComponent=nullptr;            
        }

    }

    setHoveredTab(id);
}



void TabBarWidget::mousePressEvent(QMouseEvent *event)
{
    int id = tabHitTest(event->pos().x());
    
    if (! isValidTabId(id))return;

    TabComponents* component=tabComponentsHitTest(m_mousePos,id);
    if (component){
        component->whenPressed(id,*component);
        return;
    }

    setSelectedTab(id);

    if (event->button()==Qt::LeftButton){
        m_mouseLeftPressedPos=event->pos();
        m_isMouseLeftPressed=true;
    }
    
}


void TabBarWidget::mouseReleaseEvent(QMouseEvent *event)
{

    if (event->button()==Qt::LeftButton){
        m_mouseLeftPressedPos=QPoint();
        m_isMouseLeftPressed=false;

        placeMovingTab();
        
    }

}


void TabBarWidget::leaveEvent(QEvent *event)
{

    if (m_hoveredTab) {
        m_debouncerMouseMove->stop();
        m_hoveredTab->hovered = false;
        updateTabSize(*m_hoveredTab);
        layoutTabs();
        update();
        m_hoveredTab = nullptr;
    }
}



void TabBarWidget::wheelEvent(QWheelEvent *event)
{
    // Scroll tabs horizontally with mouse wheel
    if(event->angleDelta().y() > 0){

        m_scrollOffset -= m_scrollAmount;
    }
    
    else{
        m_scrollOffset += m_scrollAmount;
    }

    // Clamp scroll offset
    m_scrollOffset = qMax(0, m_scrollOffset);
    
    if (m_hoveredTab){
        m_hoveredTab->hovered=false;
        updateTabSize(*m_hoveredTab);
        m_hoveredTab=nullptr;
    
    }
    layoutTabs();    
    update();

}



void TabBarWidget::resizeEvent(QResizeEvent *event){
    m_viewPortEndX = width();
    layoutTabs();
    update();
}
