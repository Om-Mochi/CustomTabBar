#include "TabBarWidget.h"
#include "Debug.hpp"
#include "TabBarStyle.h"
#include "TitleText.h"
#include "CustomButton.h"
#include "TabComponents.h"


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




TabId TabBarWidget::addTab(const QString &title, const QIcon &icon)
    {

    auto tab = std::make_unique<Tab>();
    TabId id=m_nextId++;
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
        tab->tabIcon=iconBtn;

    }

    TitleText* title_text=new TitleText();
    title_text->setText(title);
    title_text->setVisibility(Visibility::Always);
    title_text->setComponentSide(ComponentSide::Left);
    tab->components_list.push_back(title_text);
    tab->titleText= title_text;

    tab->index = m_tabs.size();   
    m_tabs_hash.insert(id, tab.get());
    updateTabSize(*tab);
    //setSelectedTab(tab->id);

    m_tabs.push_back(std::move(tab));
    layoutTabs(m_tabs.size() - 1);
    update();
    //limitedPaint(m_tabs.size() - 1);
    
    return id;
} 





void TabBarWidget::onCloseButtonHovered(TabId tabId,CustomButton& button){
    button.setSize(QSize(22,22));
    auto &tab=m_tabs_hash[tabId];
    updateTabSize(*tab);
    layoutTabs(tab->index);
    update();
}


void TabBarWidget::onCloseButtonHoverLeaved(TabId tabId,CustomButton& button){
    button.setSize(QSize(18,18));
    auto &tab=m_tabs_hash[tabId];
    updateTabSize(*tab);
    layoutTabs(tab->index);
    update();

}



void TabBarWidget:: onCloseButtonPressed(TabId tabID,CustomButton& btn){
    emit whenCloseButtonPressed(tabID, btn);
    removeTab(tabID);

}


void TabBarWidget::setCloseButtonIcon(QIcon& icon){
    if(m_closeButton){
        m_closeButton->setIcon(icon);
    }
}




void TabBarWidget::setSharedTabComponent(TabComponents *btn,ComponentSide side){
    m_sharedTabComponents.push_back(btn);
    btn->setComponentSide(side);
}


void TabBarWidget::setTabComponent(TabId id,TabComponents *compo,ComponentSide side){
    auto tab=getTabById(id);
    tab->components_list.push_back(compo);
    compo->setComponentSide(side);

}




void TabBarWidget::setTabFont(const QFont& font){
    m_style.font=font;
    layoutTabs();
    update();

}



void TabBarWidget::setTabTitle(TabId id,const QString& title){
    auto tab=getTabById(id);
    tab->titleText->setText(title);
    
    updateTabSize(*tab);
    layoutTabs(tab->index);
    update();

}



void TabBarWidget::setTabIcon(TabId id,const QIcon& icon){

    auto tab=getTabById(id);
    if (!tab->tabIcon){return;}
    
    tab->tabIcon->setIcon(icon);
    updateTabSize(*tab);
    layoutTabs(tab->index);
    update();

}

void TabBarWidget::setTabRect(TabId id,const QRect& rect){
    auto tab=getTabById(id);
    tab->rect=rect;
    updateTabSize(*tab);
    layoutTabs(tab->index);
    update();
    
}


TabId TabBarWidget::getSelectedTabId(){
    if (!m_selectedTab){
        return InvalidTabId;
    }

    return m_selectedTab->id;
}


TabId TabBarWidget::getHoveredTabId(){
    if (!m_hoveredTab){
        return InvalidTabId;
    }

    return m_hoveredTab->id;
}


int TabBarWidget::getIndexById(TabId id){
    return getTabById(id)->index;
}


TabId TabBarWidget::getIdByIndex(int index){
    return m_tabs[index]->id;
}

QFont TabBarWidget::getTabFont(){
    return m_style.font;
}



QRect TabBarWidget::getTabRect(TabId id){
    return getTabById(id)->rect;
}


int TabBarWidget::count()
{
    return static_cast<int>(m_tabs.size());
}


QIcon TabBarWidget::getTabIcon(TabId id)
{
    auto tab = getTabById(id);

    if (!tab || !tab->tabIcon) {
        return QIcon();
    }

    return tab->tabIcon->getIcon();
}


QString TabBarWidget::getTabTitle(TabId id){
    return getTabById(id)->titleText->getText();
}


CustomButton* TabBarWidget::getCloseButton(){
    return m_closeButton;
}



Tab* TabBarWidget::getTabById(TabId id){
    return m_tabs_hash[id];
}


Tab* TabBarWidget::getSelectedTab(){
    return m_selectedTab;
}


bool TabBarWidget::isValidTabId(TabId id){
    if (id < InvalidTabId) return true;
    else return false;
}



void TabBarWidget::setTabData(TabId id, const QVariant& data)
{
    auto &tab = m_tabs_hash[id];

    tab->data = data;
}


QVariant TabBarWidget::getTabData(TabId id)
{
    auto &tab = m_tabs_hash[id];

    return tab->data;
}


void TabBarWidget::insertTab(std::unique_ptr<Tab> tab,int index){

    ///

}

void TabBarWidget::setTabCloseble(bool enable){
    if (enable){
        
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
            width += m_style.metrics.paddingLeftRight;

        }

        else if (tab.selected && (component->getVisibility()==Visibility::Selected)){
            width += component->getSize().width();
            width += m_style.metrics.paddingLeftRight;
        }

        else if (component->getVisibility()==Visibility::Always){
            width += component->getSize().width();
            width += m_style.metrics.paddingLeftRight;
        }

    }

    for (auto component: m_sharedTabComponents){
        
        if ((tab.selected || tab.hovered) && (component->getVisibility()==Visibility::HoverAndSelected)){
            width += component->getSize().width();
            width += m_style.metrics.paddingLeftRight;

        }

        else if (tab.selected && (component->getVisibility()==Visibility::Selected)){
            width += component->getSize().width();
            width += m_style.metrics.paddingLeftRight;
        }

        else if (component->getVisibility()==Visibility::Always){
            width += component->getSize().width();
            width += m_style.metrics.paddingLeftRight;
        }
        
    }
    
    
    width += m_style.metrics.paddingLeftRight;      
    tab.rect = QRect(rect.x(), 0, width, height());

}



void TabBarWidget::removeTab(TabId id)
{
    
    auto tabPtr=m_tabs_hash[id];
    int index=tabPtr->index;
    
    if(tabPtr->selected){
        tabPtr->selected=false;
        m_selectedTab=nullptr;}
    if(tabPtr->hovered){
        tabPtr->hovered=false;
        m_hoveredTab=nullptr;}

    
    m_tabs.erase(m_tabs.begin() + index);   
    m_tabs_hash.remove(id);
    

    layoutTabs();
    repaint();
}



void TabBarWidget::layoutTabs(int start_index)
{

    if (m_tabs.empty()){
        m_firtsVisibleTabIndex= -1 ;
        m_lastVisibleTabIndex = -1 ;   
        return;
    }

    if (start_index < 0)
        start_index = 0;

    int x;

    if (start_index == 0)
        x = -m_scrollOffset;
    else{
        auto &tab=m_tabs[start_index-1];
        x = tab->rect.x() + tab-> rect.width();
        
    }
    
    
    for (int i = start_index; i < m_tabs.size(); ++i) {
        auto &tab=m_tabs[i];

        if ((x <= 0) && (0 < x + tab->rect.width())){
            m_firtsVisibleTabIndex=i;
        }
        if((x < m_viewPortEndX) && (m_viewPortEndX <= x + tab->rect.width())){
            m_lastVisibleTabIndex=i;

        }
    
        tab->index = i;

        x += m_style.metrics.tabSpacing;
        tab->rect=QRect(x, 0, tab->rect.width() ,this->height());
        x += tab->rect.width();
    }


    if (m_lastVisibleTabIndex >=  static_cast<int>(m_tabs.size()) - 2){
        m_lastVisibleTabIndex=m_tabs.size()-1;
        

    }


}


void TabBarWidget::setSelectedTab(TabId id,bool update_paint){
    Tab* tabPtr=getTabById(id);

    if (tabPtr->selected){
        return;
    }
    
    
    if (m_selectedTab){
        m_selectedTab->selected=false;
        updateTabSize(*m_selectedTab);
    }
    
    tabPtr->selected=true;
    m_selectedTab=tabPtr;
    
    if(update_paint){
        updateTabSize(*tabPtr);
        layoutTabs();
        update();
    }
    
    
}

void TabBarWidget::setSelectedTabAndNotify(TabId id,bool update_paint){
    setSelectedTab(id);
    emit whenTabSelected(id,this);
}



void TabBarWidget::setHoveredTab(TabId id,bool update_paint){
    
    Tab* tabPtr=getTabById(id);
    
    if (tabPtr->hovered){
        return;
    }
    
    if (m_hoveredTab){
        m_hoveredTab->hovered=false;
        updateTabSize(*m_hoveredTab);
        emit whenTabHovereLeave(m_hoveredTab->id,this);
    }
    

    if (!tabPtr->selected){
        tabPtr->hovered=true;
        m_hoveredTab=tabPtr;
    }
    
    if(update_paint){
        updateTabSize(*tabPtr);
        layoutTabs();
        update();
    }
    
}

void TabBarWidget::setHoveredTabAndNotify(TabId id,bool update_paint){
    setHoveredTab(id);
    Tab* tabPtr=getTabById(id);
    if (!tabPtr->selected){
        emit whenTabHovered(tabPtr->id,this);
    }
}


void TabBarWidget::clearHoveredTab(){
    
    if (m_hoveredTab){
        m_hoveredTab->hovered=false;
        updateTabSize(*m_hoveredTab);
        //update(m_hoveredTab->rect);
        layoutTabs();
        update();
        //emit whenTabHovereLeave(m_hoveredTab->id,this);
    }
    
}

void TabBarWidget::paintEvent(QPaintEvent *event)
{
    if(m_firtsVisibleTabIndex == -1)return;
    
    QPainter p(this);

    const QRegion &dirtyRegion = event->region();
    


    for (int i = m_firtsVisibleTabIndex;
        i <= m_lastVisibleTabIndex;
        ++i)
        {
            Tab &tab = *m_tabs[i];

            
            //if (!dirtyRegion.intersects(tab.rect))continue;
            paintTab(p, tab);
    }

    if (m_movingTab && (!m_tabPlaceIndicatorRect.isNull())){
        p.fillRect(m_tabPlaceIndicatorRect,m_style.colors.placeTabIndicatore);
        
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



TabId TabBarWidget::tabHitTest(int mouseX) const
{
    //tab pos (x or end_x) is already strored in sorted way
    //applied binary search for find Tab using mouseX pos
    int x, end_x ,width;
    int low = 0;
    int high = m_tabs.size() - 1;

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
    return InvalidTabId;
}



TabComponents* TabBarWidget::tabComponentsHitTest(QPoint mousePos,int tab_index) {

    auto &tab=m_tabs_hash[tab_index];
    QRect &rect=tab->rect;
    
    if (!tab->selected && !tab->hovered){
        return nullptr;
    }

    
    for (int i=0; i < m_sharedTabComponents.size(); i++){
        TabComponents* component=m_sharedTabComponents[i];

        QRect rect_c=component->getRect();
        
        if (rect_c.contains(mousePos) && component->isClickable()){
            return component;

        }
    
    for (int i=0; i < tab->components_list.size();i++){
        TabComponents* component=tab->components_list[i];
        
        QRect rect_c=component->getRect();
        
        if (rect_c.contains(mousePos) && component->isClickable()){
            return component;
        }
        
    }
    }
    return nullptr;
}

void TabBarWidget::processTabMove()
{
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
            m_movingTabPlaceIndex=tab->index;
        
        }
        else {
            indicatore_rect.setX(rect.right()+1);    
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
    m_movingTab->selected=false;
    m_selectedTab=nullptr;

    update();
    
}

void TabBarWidget::mouseMoveEvent(QMouseEvent *event)
{
    m_mousePos=event->pos();
    
    if (m_isMouseLeftPressed){

        const int distance =
            std::abs(m_mousePos.x() - m_mouseLeftPressedPos.x()) +
            std::abs(m_mousePos.y() - m_mouseLeftPressedPos.y());

        constexpr int dragThreshold = 10;

        if (distance < dragThreshold)
            return;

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

        setSelectedTabAndNotify(id,false);

        m_movingTab=nullptr;
        m_tabPlaceIndicatorRect=QRect();
        updateTabSize(* m_tabs[m_movingTabPlaceIndex]);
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

    setHoveredTabAndNotify(id);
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

    setSelectedTabAndNotify(id);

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
        emit whenTabHovereLeave(m_hoveredTab->id, this);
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
