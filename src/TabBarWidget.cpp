#include "TabBar/TabBarWidget.h"
#include "TabBar/Debug.hpp"
#include "TabBar/TabBarStyle.h"
#include "TitleText.h"
#include "CustomButton.h"
#include "ComponentInterface.h"
#include "TabBar/TabAnimator.h"


#include <QPainter>
#include <QMouseEvent>
#include <QWheelEvent>
#include <algorithm>
#include <asm-generic/errno.h>
#include <cstdarg>
#include <iostream>
#include <mutex>
#include <qapplication.h>
#include <qcolor.h>
#include <qdebug.h>
#include <qevent.h>
#include <qfont.h>
#include <qglobal.h>
#include <qicon.h>
#include <qlist.h>
#include <qnamespace.h>
#include <qnumeric.h>
#include <qobject.h>
#include <qobjectdefs.h>
#include <qpainter.h>
#include <qpen.h>
#include <qpixmap.h>
#include <qpoint.h>
#include <qregion.h>
#include <qsize.h>
#include <qtextdocument.h>
#include <qtimer.h>
#include <qtmetamacros.h>
#include <qwindowdefs.h>
#include <qstyle.h>
#include <QStyleOptionButton>
#include <QTimer>
#include <thread>
#include <utility>
#include <vector>


TabBarStyle TabBarWidget::m_style=TabBarStyle();
ComponentType TabBarWidget::m_nextComponentType=20;

TabBarWidget::TabBarWidget(QWidget *parent)
    : QWidget(parent)
{

    m_viewPortRight=width();
    setMouseTracking(true);
    setFixedHeight(35);

    m_CloseButtonType=initComponentType();
    m_TabIconType=initComponentType();
    m_TitleTextType=initComponentType();


    m_debouncerMouseMove=new QTimer(this);
    m_debouncerMouseMove->setSingleShot(true);
    m_debouncerMouseMove->setInterval(MouseMoveInterval);
    

    connect(m_debouncerMouseMove, &QTimer::timeout,
            this, &TabBarWidget::processMouseMove);
            
    m_autoTabScrollTimer=new QTimer(this);
    
    connect(m_autoTabScrollTimer, &QTimer::timeout,
            this, &TabBarWidget::autoTabScrollWhenTabMoving);

        
}


// Creates a new Tab, wires up its icon/title components, appends it to the
// end of the tab list, and lays out only the newly added tab (start_index =
// last index) rather than re-laying out everything.
TabId TabBarWidget::addTab(const QString &title, const QIcon &icon)
    {

    auto tab = std::make_unique<Tab>();
    TabId id=m_nextId++;
    tab->id = id;
    //tab->title = title;
    //tab->icon = icon;

    // Icon is optional: only build/attach an icon button if one was passed in.
    if (!icon.isNull()){

        CustomButton* iconBtn=new CustomButton();
        iconBtn->m_icon=icon;

        iconBtn->setSize(QSize(18,18));
        iconBtn->setBgColor(QColor());
        iconBtn->setVisibility(Visibility::Always);
        iconBtn->setComponentSide(ComponentSide::Left);
        iconBtn->setComponentType(m_TabIconType);
        tab->components_list.push_back(iconBtn);
        tab->tabIcon=iconBtn;

    }

    // Title text is always present.
    TitleText* title_text=new TitleText();
    title_text->setText(title);
    title_text->setVisibility(Visibility::Always);
    title_text->setComponentSide(ComponentSide::Left);
    title_text->setComponentType(m_TitleTextType);

    tab->components_list.push_back(title_text);
    tab->titleText= title_text;

    // index is provisional here (current size, i.e. "will be last"); it gets
    // reassigned authoritatively for every tab inside layoutVisibleTabsOnly();.
    tab->index = m_tabs.size();   
    m_tabs_hash.insert(id, tab.get());
    
    //  updateVisibleTabSizes();
    updateComponentShowOrHideState(id);
    updateTabSize(*tab);
    //setSelectedTab(tab->id);
    
    // Only the new tab's index needs (re)layout since prior tabs are unaffected.
    renderTabToPixmap(tab->id);
    layoutVisibleTabsOnly();
    
    m_tabs.push_back(std::move(tab));
    update();
    //limitedPaint(m_tabs.size() - 1);
    
    return id;
} 

ComponentType TabBarWidget::initComponentType(){
    return ++TabBarWidget::m_nextComponentType;
}

Component* TabBarWidget::getTabComponentByComponentType(TabId tab_id,ComponentType component_type){
    auto tab =getTabById(tab_id);
    
    if(!tab)return nullptr;

    for (int i=0;i<tab->components_list.size();++i){
        auto component=tab->components_list[i];

        if(component->getComponentType()==component_type){
            return component;
        }
    }
    return nullptr;
}


void TabBarWidget::onCloseButtonHovered(TabId tabId,Component* component){
    CustomButton* button=qobject_cast<CustomButton*>(component);
    emit whenCloseButtonMouseEnter(tabId, button);
    auto &tab=m_tabs_hash[tabId];
    updateTabSize(*tab);
    renderTabToPixmap(tab->id);
    //layoutTabs(tab->index);
    //layoutVisibleTabsOnly();
    update(tab->rect);
}


void TabBarWidget::onCloseButtonHoverLeaved(TabId tabId,Component* component){
    CustomButton* button=qobject_cast<CustomButton*>(component);
    emit whenCloseButtonMouseLeave(tabId, button);

    auto &tab=m_tabs_hash[tabId];
    updateTabSize(*tab);
    renderTabToPixmap(tab->id);
    //layoutTabs(tab->index);
    //layoutVisibleTabsOnly();
    update(tab->rect);
}



void TabBarWidget:: onCloseButtonPressed(TabId tabID,Component* component){
    CustomButton* button=qobject_cast<CustomButton*>(component);
    emit whenCloseButtonPressed(tabID, button);
    onComponentPressed(tabID,button);
    
    removeTab(tabID);

}


void TabBarWidget::setCloseButtonIcon(const QIcon& icon){
    if(m_closeButton){
        m_closeButton->setIcon(icon);
    }
}



void TabBarWidget::setSharedTabComponent(Component *compo,ComponentSide side){
    
    if (side==ComponentSide::Left){
        int left_last_index=0;

        for (Component* component:m_sharedTabComponents){
            
            if (component->getComponentSide()==ComponentSide::Right){
                break;
            }

            ++left_last_index;
        }

        m_sharedTabComponents.insert(m_sharedTabComponents.begin()+left_last_index,compo);

    }
    else {
        m_sharedTabComponents.push_back(compo);
    }

    //connect(compo, &Component::whenMouseEnter,
    //this, &TabBarWidget::onComponentMouseEnter);
    //
    //connect(compo, &Component::whenMouseLeave,
    //this, &TabBarWidget::onComponentMouseLeave);
    //
    //connect(compo, &Component::whenPressed,
    //this, &TabBarWidget::onComponentPressed);
    
    compo->setComponentSide(side);

}


void TabBarWidget::setTabComponent(TabId id,Component *compo,ComponentSide side){
    auto tab=getTabById(id);


    int left_last_index=0;

    for (Component* component:tab->components_list){
        
        if (component->getComponentSide()==ComponentSide::Right){
            break;
        }

        ++left_last_index;
    }

    tab->components_list.insert(tab->components_list.begin()+left_last_index,compo);

    compo->setComponentSide(side);

}

TabBarStyle TabBarWidget::getTabBarStyle(){
    return m_style;
}

void TabBarWidget::setTabBarStyle(TabBarStyle& style){
    m_style=style;
    updateVisibleTabSizes();
    layoutVisibleTabsOnly();
    update();
}



void TabBarWidget::setTabFont(const QFont& font){
    m_style.font=font;
    layoutVisibleTabsOnly();
    update();

}


void TabBarWidget::setTabTitle(TabId id,const QString& title){
    auto tab=getTabById(id);
    tab->titleText->setText(title);
    
    updateVisibleTabSizes();
    //layoutTabs(tab->index);
    layoutVisibleTabsOnly();
    update();

}



void TabBarWidget::setTabIcon(TabId id,const QIcon& icon){

    auto tab=getTabById(id);
    if (!tab->tabIcon){return;}
    
    tab->tabIcon->setIcon(icon);
    updateTabSize(*tab);
    renderTabToPixmap(tab->id);

    //layoutTabs(tab->index);
    layoutVisibleTabsOnly();
    update();

}

void TabBarWidget::setTabRect(TabId id,const QRect& rect){
    auto tab=getTabById(id);
    tab->rect=rect;
    updateTabSize(*tab);
    renderTabToPixmap(tab->id);

    //layoutTabs(tab->index);
    layoutVisibleTabsOnly();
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

ComponentType TabBarWidget::getCloseButtonType()    {return m_CloseButtonType;}
ComponentType TabBarWidget::getTitleTextType()      {return m_TitleTextType;}
ComponentType TabBarWidget::getTabIconButtonType()  {return m_TabIconType;}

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

void TabBarWidget::setCloseButtonType(ComponentType type){
    
    m_CloseButtonType=type;
    m_closeButton->setComponentType(type);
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
            m_closeButton->setVisibility(Visibility::HoverAndActivated);
            m_closeButton->setComponentType(m_CloseButtonType);
            //setCustomButtons(closeButton,Sides::Right);
            m_closeButton->setComponentSide(ComponentSide::Right);

            //tab->components_list.insert(tab->components_list.end(),m_closeButton);
            m_sharedTabComponents.push_back(m_closeButton);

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

void TabBarWidget::onComponentMouseEnter(TabId id,Component* component){
    emit whenComponentMouseEnter(this,id, component);
}

void TabBarWidget::onComponentPressed(TabId id,Component* component){
    emit whenComponentPressed(this,id, component);
}

void TabBarWidget::onComponentMouseLeave(TabId id,Component* component){
    emit whenComponentMouseLeave(this,id, component);
}


void TabBarWidget::animateTab(Tab& tab,int current_w,int target_w){
    
    if (tab.animating){
        return;
    }
        
    tab.animator=std::make_unique<TabAnimator>();
    AnimationValues anival;

    anival.tabIndex=tab.index;

    if(current_w==target_w){}

    anival.currentOpacity=0.0;
    anival.currentValue=current_w;
    anival.targetValue=target_w;

    connect(
        tab.animator.get(),
        &TabAnimator::animationStep,
        this,
        &TabBarWidget::onAnimationSteps
    );

    connect(tab.animator.get(), &TabAnimator::whenAnimationFinish, this,&TabBarWidget::onAnimationFinish);

    tab.animating=true;

    tab.animator->startAnimate(anival);
}

void TabBarWidget::onAnimationSteps(AnimationValues& val){
    Tab* tab=&*m_tabs[val.tabIndex];
    
    tab->rect.setWidth(val.currentValue);
    renderTabToPixmap(tab->id);
    layoutVisibleTabsOnly();
    update();
}


void TabBarWidget::onAnimationFinish(AnimationValues& val){
    Tab *tab = &*m_tabs[val.tabIndex];

    tab->animating = false;
    tab->animator.reset();                
    
    updateComponentShowOrHideState(tab->id);
    updateTabSize(*tab);
    renderTabToPixmap(tab->id);
    update();
                
}

void TabBarWidget::updateComponentRect(Component* component,QRect& tab_rect){

    int x=tab_rect.x();
    //int end_x=tab_rect.right();
    int y=0;
    QSize size=component->getSize();
    y=((tab_rect.y()+tab_rect.height())/2)-(size.height() / 2);

    x = (tab_rect.right() - size.width()) - m_style.metrics.paddingLeftRight;
    QRect rect_c=QRect(x,y,size.width(),size.height());
    component->setRect(rect_c);
    //component->paint(p);
    //x += size.width();   

}

void TabBarWidget::updateVisibleTabSizes(int start_index){

    if(m_firtsVisibleTabIndex<0)return;

    if (start_index < 0){ 
        start_index=m_firtsVisibleTabIndex;
    }

    for (int i=start_index;i <= m_lastVisibleTabIndex; ++i){

        updateTabSize(*m_tabs[i]);
    }

}

QList<Component*> TabBarWidget::updateComponentShowOrHideState(TabId tab_id){
    auto tab=getTabById(tab_id);

    QList<Component*> visible_components;

    if(!tab)return visible_components;

    for (int i=0;i<tab->components_list.size();++i){
        auto component=tab->components_list[i];

        if ((tab->selected || tab->hovered) && (component->getVisibility()==Visibility::HoverAndActivated)){        
            component->show();
            visible_components.append(component);
        }

        else if (tab->selected && (component->getVisibility()==Visibility::Activated)){
            component->show();
            visible_components.append(component);

        }
        
        else if (tab->hovered && (component->getVisibility()==Visibility::Hover)){
            component->show();
            visible_components.append(component);
        }
        
        else if (component->getVisibility()==Visibility::Always){
            component->show();
            visible_components.append(component);

        }
        
        else if (component->getVisibility()==Visibility::Manual){
            continue;
        }

        else {
            component->hide();
        }
    }

    for (int i=0;i<m_sharedTabComponents.size();++i){
        auto component=m_sharedTabComponents[i];

        if ((tab->selected || tab->hovered) && (component->getVisibility()==Visibility::HoverAndActivated)){        
            component->show();
            visible_components.append(component);
        }

        else if (tab->selected && (component->getVisibility()==Visibility::Activated)){
            component->show();
            visible_components.append(component);

        }
        
        else if (tab->hovered && (component->getVisibility()==Visibility::Hover)){
            component->show();
            visible_components.append(component);
        }

        else {
            component->hide();
        }
    }
    return visible_components;
}


// Recomputes a tab's width from the sum of its visible components (icon,
// title, close button, etc.), given the tab's current selected/hovered
// state. Each visible component contributes its own width plus one
// paddingLeftRight gap; the tab also gets a leading and trailing padding
// gap. Must be called whenever a tab's selected/hovered state or its
// component set/content changes, since that changes which components are
// visible and therefore the total width.
void TabBarWidget::updateTabSize(Tab& tab){
    QRect temp_rect=tab.rect;
    int width=0;

    //width += TabBarStyle::paddingLeftRight;    
    //width += TabBarStyle::iconSize.width();
    //width += TabBarStyle::paddingLeftRight;
    //QFontMetrics fm(TabBarStyle::m_tabFont);
    //width += fm.horizontalAdvance(tab.title);
    //width += TabBarStyle::paddingLeftRight;
    width += m_style.metrics.paddingLeftRight;
      
    // Per-tab components (icon, title text, etc.): only count ones that are
    // actually visible given the tab's current selected/hovered state.
    for (auto component : tab.components_list)
    {        
        QSize size=component->getSize();

        if (!component->isHidden()){
            width += component->getSize().width();
            width += m_style.metrics.paddingLeftRight;
            temp_rect.setWidth(width);
        }
        else{
            component->setRect(QRect());
        }

    }

    // Shared components (e.g. the close button) applied to every tab; same
    // visibility rules as above.
    if(tab.selected || tab.hovered){
    }

    for (auto component: m_sharedTabComponents){
        QSize size=component->getSize();

        if (!component->isHidden()){
            width += component->getSize().width();
            width += m_style.metrics.paddingLeftRight;
            temp_rect.setWidth(width);
        }
        else{
            component->setRect(QRect());
        }

    }
    
    // Trailing padding after the last component.

    //width += m_style.metrics.paddingLeftRight;      
    tab.rect = QRect(temp_rect.x(), 0, width, height());
    
    if(tab.selected || tab.hovered){
       //layoutTabs(tab.index);
       layoutVisibleTabsOnly();
   }
}


void TabBarWidget::updateTabPaint(TabId id){

    auto tab=getTabById(id);
    updateComponentShowOrHideState(id);
    updateTabSize(*tab);
    //layoutTabs(tab->index);
    renderTabToPixmap(tab->id);
    layoutVisibleTabsOnly();
    update();
}
 

void TabBarWidget::updateTabIndexes(int from){

    for(int i=from;i<m_tabs.size();++i){
        m_tabs[i]->index=i;
    }
}


void TabBarWidget::removeTab(TabId id)
{
    auto tabPtr=m_tabs_hash[id];
    int index=tabPtr->index;

    int tabWidth=tabPtr->rect.width();

    if(tabPtr->selected){
        tabPtr->selected=false;
        m_selectedTab=nullptr;}
    if(tabPtr->hovered){
        tabPtr->hovered=false;
        m_hoveredTab=nullptr;}

    m_tabs.erase(m_tabs.begin() + index);   
    m_tabs_hash.remove(id);

    for (int i=index;i< m_tabs.size();++i){
        m_tabs[i]->index=i;
    }
    
    tabWidth+=m_style.metrics.tabSpacing;
    adjustVisibleLayoutOnTabSizeChange(index,tabWidth);
    layoutVisibleTabsOnly();
    update();
}

//Keep the visible layout aligned when a tab before the first visible tab changes size.
void TabBarWidget::adjustVisibleLayoutOnTabSizeChange(int source_tab_index,int width_diff){

    if (m_firtsVisibleTabIndex < 0 || m_firtsVisibleTabIndex < source_tab_index || m_tabs.empty()){
        return;
    }

    auto& tab=m_tabs[m_firtsVisibleTabIndex];
    tab->rect.moveLeft(tab->rect.x() - width_diff);
}

// NOTE: no longer called (see adjustTabScrollOnTabSelection, which now
// computes the new first-visible tab itself via a width-based backward
// walk). Left in place only because TabBarWidget.h may still declare it.
// If unused elsewhere, this and its declaration can be removed — as
// written it also has two separate bugs: the final `else` branch resets
// `left` to 0 without advancing `final_index` (so it can re-settle on the
// original tab instead of continuing the walk), and the loop has no upper
// bound on `final_index`, so it can walk past the end of m_tabs and index
// out of range if `left` never satisfies the exit condition.
void TabBarWidget::findAndSetFirstVisibleTab(Tab& from_tab){
    int final_index=from_tab.index;
    int left=from_tab.rect.left();

    while (true){
        
        if(final_index < 0)break;

        auto& tab=m_tabs[final_index];
        
        QRect rect=tab->rect;
        
        rect.moveLeft(left);

        if ((rect.x() <= 0) && (0 < rect.right())){
            m_firtsVisibleTabIndex=final_index;
            break;
        }
        else if (0 > rect.right()){
            ++final_index;
            left=rect.right()+m_style.metrics.tabSpacing;
        }
        else{
            left=0;
        }
        
        
    }
}

void TabBarWidget::layoutVisibleTabsOnly(){

    if (m_tabs.empty()){
        m_firtsVisibleTabIndex = -1 ;
        m_lastVisibleTabIndex = -1 ;   
        return;
    }
    int x=0;
    int total_tabs=static_cast<int>(m_tabs.size());
    
    
    if(m_lastVisibleTabIndex < 0){
        m_firtsVisibleTabIndex = 0;
        m_lastVisibleTabIndex = total_tabs-1;
    }


    auto& firstVisibleTab=m_tabs[m_firtsVisibleTabIndex];
    QRect fvtRect=firstVisibleTab->rect;
    
    fvtRect.setX(firstVisibleTab->rect.x() + m_scrollValue);
    fvtRect.setRight(firstVisibleTab->rect.right() + m_scrollValue); 
    
    if (((fvtRect.x()-m_style.metrics.tabSpacing) <= 0) && (0 < fvtRect.right())){
    }
    else {
        //if positive 
        if (m_scrollValue >= 1) {

            if (m_firtsVisibleTabIndex-1 < 0){
                m_firtsVisibleTabIndex=0;
                m_indicatorColor=m_style.colors.outOfViewPortIndicatore;
                return;
            }
            auto& prevTab = m_tabs[m_firtsVisibleTabIndex - 1];

            prevTab->rect.moveLeft(
                (firstVisibleTab->rect.x() - prevTab->rect.width())
                - m_style.metrics.tabSpacing
            );

            m_firtsVisibleTabIndex -= 1;
        }
        else if (m_scrollValue <= -1){
            if (m_firtsVisibleTabIndex + 1 > total_tabs - 1){
                // Already at the last tab — nothing further to reveal.
                m_firtsVisibleTabIndex = total_tabs - 1;
                m_indicatorColor = m_style.colors.outOfViewPortIndicatore;
                m_scrollValue = 0;
                return;
            }
            m_firtsVisibleTabIndex += 1;
        }

    }
    
    //auto &lastVisibleTab=m_tabs[m_lastVisibleTabIndex];

    if (m_lastVisibleTabIndex > (total_tabs-1)){
        m_lastVisibleTabIndex=total_tabs-1;
        m_indicatorColor=m_style.colors.outOfViewPortIndicatore;
    }

    if ((m_tabs[m_lastVisibleTabIndex]->rect.right() + m_style.metrics.tabSpacing) < m_viewPortRight){
        if (m_scrollValue <= 1){
            m_indicatorColor=m_style.colors.outOfViewPortIndicatore;
            m_scrollValue=0;
        }
    }


    x=m_tabs[m_firtsVisibleTabIndex]->rect.x() + m_scrollValue;
    x-=m_style.metrics.tabSpacing;

    for(int i=m_firtsVisibleTabIndex;i <= (total_tabs-1);++i){

        auto& tab=m_tabs[i];
        
        x+=m_style.metrics.tabSpacing;

        tab->rect=QRect(x, 0, tab->rect.width() ,this->height());

        m_lastVisibleTabIndex=i;
        tab->index=i;

        if((tab->rect.x() < m_viewPortRight) && (m_viewPortRight <= (tab->rect.right()+m_style.metrics.tabSpacing))){
            break;
        }


        x+=tab->rect.width();
        //tab->rect.setRight();
    }

    
}


// Positions tabs left-to-right starting from start_index (default 0 = full
// relayout), reusing each tab's already-computed width (see updateTabSize)
// and just placing its x. Tabs before start_index are assumed to already be
// correctly positioned, so passing a later start_index avoids re-laying out
// tabs that didn't change (e.g. after appending one new tab).
// As a side effect this also determines which tabs are within the visible
// viewport ([0, m_viewPortEndX)) and records the first/last visible index,
// which paintEvent() uses to only paint visible tabs.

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

    if (start_index == 0){

        // Starting from scratch: apply the horizontal scroll offset so
        // scrolled-past tabs land at negative x (off-screen to the left).
        x = -m_scrollOffset;
    }
    else{
        // Resuming mid-list: continue immediately after the previous tab,
        // which is assumed to already be correctly positioned.
        auto &tab=m_tabs[start_index-1];
        x = tab->rect.x() + tab-> rect.width();
        
    }
    
    for (int i = start_index; i < m_tabs.size(); ++i) {
        auto &tab=m_tabs[i];

        // Track the first tab that straddles or is inside the left edge (x<=0)...
        if ((x <= 0) && (0 < x + tab->rect.width())){
            m_firtsVisibleTabIndex=i;
        }
        // ...and the first tab that straddles or reaches the right edge (viewport end).
        if((x < m_viewPortRight) && (m_viewPortRight <= x + tab->rect.width())){
            m_lastVisibleTabIndex=i;

        }
    
        // index is the authoritative source of truth for a tab's position
        // in m_tabs (addTab/insertTab only set a provisional value).
        tab->index = i;

        x += m_style.metrics.tabSpacing;
        tab->rect=QRect(x, 0, tab->rect.width() ,this->height());
        x += tab->rect.width();
    }


    // Guard: if the detected last-visible tab is one of the final two tabs,
    // just clamp to the actual last tab so a partially-cut-off final tab
    // still counts as visible (avoids leaving the trailing tab unpainted).
    if (m_lastVisibleTabIndex >=  static_cast<int>(m_tabs.size()) - 2){
        m_lastVisibleTabIndex=m_tabs.size()-1;
    }

    
}


// Marks the given tab as selected, deselecting whatever was previously
// selected first (only one tab can be selected at a time). update_paint
// lets callers that will trigger their own layout/paint afterward (e.g.
// placeMovingTab) skip the redundant work here.
void TabBarWidget::setTabSelected(TabId id,bool update_paint){
    Tab* tabPtr=getTabById(id);
    
    if (tabPtr->selected){
        return;
    }

    int current_w=tabPtr->rect.width();
    
    if (tabPtr->hovered){
        clearHoveredTab();
    }

    clearSelectedTab();
    
    tabPtr->selected=true;
    m_selectedTab=tabPtr;
    //updateComponentShowOrHideState(id);
    
    if(update_paint){
        adjustTabScrollOnTabSelection(*m_selectedTab);
        //updateVisibleTabSizes();
        if(m_selectedTab->animating){
            
            m_selectedTab->animating=false;
            m_selectedTab->animator->stop();
            m_selectedTab->animator.reset();
            
        }
        
        m_selectedTab->selected=true;
        updateComponentShowOrHideState(m_selectedTab->id);
        updateTabSize(*m_selectedTab);
        int target_w=m_selectedTab->rect.width();
        
        //updateComponentShowOrHideState(m_selectedTab->id);
        //updateTabSize(*m_selectedTab);
        //m_selectedTab->selected=true;

        animateTab(*m_selectedTab,current_w,target_w);
        
        //updateTabSize(*tabPtr);
        //updateVisibleTabSizes();
        //renderTabToPixmap(id);

        //layoutVisibleTabsOnly();
        //update();

    }
      
}

void TabBarWidget::clearSelectedTab(){
    if (!m_selectedTab)return;


    if(m_selectedTab->animating){
                
            m_selectedTab->animating=false;
            m_selectedTab->animator->stop();
            m_selectedTab->animator.reset();
            
        }

    
    m_selectedTab->selected=true;
    updateComponentShowOrHideState(m_selectedTab->id);
    updateTabSize(*m_selectedTab);
    int current_w=m_selectedTab->rect.width();
    
    m_selectedTab->selected=false;
    updateComponentShowOrHideState(m_selectedTab->id);
    updateTabSize(*m_selectedTab);
    int target_w=m_selectedTab->rect.width();

    adjustVisibleLayoutOnTabSizeChange(m_selectedTab->index,current_w-target_w);

    if ((m_selectedTab->index >= m_firtsVisibleTabIndex) && (m_selectedTab->index <= m_lastVisibleTabIndex)){
        animateTab(*m_selectedTab,current_w,target_w);
    }

    //updateComponentShowOrHideState(m_selectedTab->id);
    //int old_width=m_selectedTab->rect.width();
    //updateTabSize(*m_selectedTab);
    //int new_width=m_selectedTab->rect.width();

    //renderTabToPixmap(m_selectedTab->id);
    //layoutVisibleTabsOnly();
    //update();

    m_selectedTab=nullptr;
}

void TabBarWidget::setTabSelectedAndNotify(TabId id,bool update_paint){
    setTabSelected(id);
    emit whenTabSelected(id,this);
}

    
bool TabBarWidget::isTabSelected(const TabId tab_id){
    if(tab_id==getSelectedTabId())return true;
    else return false;
}
bool TabBarWidget::isTabHovered(const TabId tab_id){
    if(tab_id==getHoveredTabId())return true;
    else return false;
}


void TabBarWidget::adjustTabScrollOnTabSelection(Tab& target_tab){
    if (target_tab.index <= m_firtsVisibleTabIndex){

        target_tab.rect.moveLeft(0);
        m_firtsVisibleTabIndex=target_tab.index;
    }

    else if(target_tab.index >= m_lastVisibleTabIndex){
        //m_lastVisibleTabIndex=0;
        target_tab.rect.moveLeft(0);

        for (int i=m_lastVisibleTabIndex;i<=target_tab.index;++i){
            scrollTabs(DirectionRight);

            if((target_tab.rect.x()==0) || (target_tab.rect.right()>m_viewPortRight)){
                i=0;
            }
            else {
                i=m_lastVisibleTabIndex;        
            }
        }   

    }

}


// Marks the given tab as hovered, clearing any previous hover first. A
// selected tab is never also marked hovered (selection takes visual
// priority — see paintTab), even though this function is still called for
// it so the previous hover gets cleared correctly.
void TabBarWidget::setTabHovered(TabId id,bool update_paint){
    
    Tab* tabPtr=getTabById(id);
    
    if (tabPtr->hovered){
        return;
    }
    
    clearHoveredTab();
    
    if (tabPtr->selected){
        return;
    }
    
    tabPtr->hovered=true;
    m_hoveredTab=tabPtr;
    updateComponentShowOrHideState(id);
    QApplication::setOverrideCursor(Qt::PointingHandCursor);
    
    if(update_paint){
        //updateTabSize(*tabPtr);
        //renderTabToPixmap(id);

        
        if(m_hoveredTab->animating){
            
            m_hoveredTab->animating=false;
            m_hoveredTab->animator->stop();
            m_hoveredTab->animator.reset();
            
        }
        
        int current_w=m_hoveredTab->rect.width();
        m_hoveredTab->hovered=true;
        updateComponentShowOrHideState(m_hoveredTab->id);
        updateTabSize(*m_hoveredTab);
        int target_w=m_hoveredTab->rect.width();

        m_hoveredTab->hovered=false;
        updateComponentShowOrHideState(m_hoveredTab->id);
        updateTabSize(*m_hoveredTab);

        m_hoveredTab->hovered=true;
        animateTab(*m_hoveredTab,current_w,target_w);
        //layoutVisibleTabsOnly();
        //update();
    }
    
}

void TabBarWidget::setTabHoveredAndNotify(TabId id,bool update_paint){
    setTabHovered(id,update_paint);
    Tab* tabPtr=getTabById(id);

    if (!tabPtr->selected){
        emit whenTabHovered(tabPtr->id,this);
    }
}


void TabBarWidget::clearHoveredTab(){
    
    if (m_hoveredTab){
        //updateComponentShowOrHideState(m_hoveredTab->id);
        //updateTabSize(*m_hoveredTab);
        //update(m_hoveredTab->rect)
        // ;

        if(m_hoveredTab->animating){
            
            m_hoveredTab->animating=false;
            m_hoveredTab->animator->stop();
            m_hoveredTab->animator.reset();
            
        }

        m_hoveredTab->hovered=true;
        updateComponentShowOrHideState(m_hoveredTab->id);
        updateTabSize(*m_hoveredTab);
        int current_w=m_hoveredTab->rect.width();
        
        m_hoveredTab->hovered=false;
        updateComponentShowOrHideState(m_hoveredTab->id);
        updateTabSize(*m_hoveredTab);
        int target_w=m_hoveredTab->rect.width();


        animateTab(*m_hoveredTab,current_w,target_w);


        //renderTabToPixmap(m_hoveredTab->id);
        //layoutVisibleTabsOnly();
        //update();
        emit whenTabHovereLeave(m_hoveredTab->id,this);
        m_hoveredTab=nullptr;
    }
    
}

void TabBarWidget::processTabLeave(){
    if(m_hoveredTab){   
        processComponentLeave(m_hoveredTab->id);
        clearHoveredTab();
    }

    if(m_selectedTab){
        processComponentLeave(m_selectedTab->id);
    }
    
    QApplication::setOverrideCursor(Qt::ArrowCursor);
}

void TabBarWidget::processTabEnter(TabId tab_id){
    setTabHoveredAndNotify(tab_id);
    QApplication::setOverrideCursor(Qt::PointingHandCursor);
}


void TabBarWidget::processComponentEnter(Component* component,TabId tab_id){

    if (component->isMouseOver()){
        return;
    }    
    if (m_mouseOveredComponent){
        m_mouseOveredComponent->setMouseOver(false);
        //m_mouseOveredComponent->whenMouseLeave(id, m_mouseOveredComponen);
        onComponentMouseLeave(tab_id, m_mouseOveredComponent);
        m_mouseOveredComponent=nullptr; 
    }
    m_mouseOveredComponent=component;
    component->setMouseOver(true);
    onComponentMouseEnter(tab_id, component);

}


void TabBarWidget::processComponentLeave(TabId tab_id){

    if (m_mouseOveredComponent){
        
        m_mouseOveredComponent->setMouseOver(false);
        //m_mouseOveredComponent->whenMouseLeave(tab_id, m_mouseOveredComponent);
        onComponentMouseLeave(tab_id, m_mouseOveredComponent);
        m_mouseOveredComponent=nullptr;
    
    }

}


void TabBarWidget::renderTabToPixmap(TabId tabId)
{
    if (!isValidTabId(tabId))
        return;

    auto tab = getTabById(tabId);
    auto back_rect=tab->rect;
    
    tab->rect.moveLeft(0);

    QPixmap pix(tab->rect.size());
    pix.fill(Qt::transparent);

    QPainter painter(&pix);
    // Convert widget coordinates into pixmap-local coordinates.
    //painter.translate(-tab->rect.topLeft());

    paintTab(painter, *tab);

    tab->rect=back_rect;
    tab->tabPix = pix;

}

void TabBarWidget::paintEvent(QPaintEvent *event)
{
    // -1 means there are no tabs (see layoutTabs) — nothing to paint.
    if(m_firtsVisibleTabIndex == -1)return;
    
    QPainter p(this);

    //const QRegion &dirtyRegion = event->region();
    
    for (int i = m_firtsVisibleTabIndex;
        i <= m_lastVisibleTabIndex;
        ++i)
        {
            Tab &tab = *m_tabs[i];
            //paintTab(p, tab);
            //createTabAsPixmap(tab.id);
            p.drawPixmap(tab.rect.topLeft(),tab.tabPix);
    }

    if (m_movingTab && (!m_tabPlaceIndicatorRect.isNull())){
        p.fillRect(m_tabPlaceIndicatorRect,m_indicatorColor);
        
    }
}



// Paints a single tab's background, its components (icon/title/close
// button, filtered by the matching Visibility level), and its border. Which
// branch runs is mutually exclusive and priority-ordered: hovered beats
// selected beats plain/background, matching how updateTabSize() decides
// visibility for HoverAndActivated vs Activated vs Always components.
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
        paintTabComponents(p, tab, Visibility::Activated);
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

// Draws whichever edges are enabled in m_style.borders (a bitmask of
// BorderSide flags), each edge checked independently so any combination
// (e.g. Bottom only, or Left|Right) can be configured via the style.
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


// Lays out and paints a tab's components left-to-right (ComponentSide::Left,
// growing rightward from x) and right-to-left (ComponentSide::Right,
// growing leftward from end_x), then does the same for the shared
// components (e.g. close button) — which are only drawn at all when the
// tab is selected or hovered, matching their HoverAndActivated/Activated
// visibility semantics from updateTabSize().
// Note: the `v` parameter is currently unused for filtering here (filtering
// already happened via updateTabSize/visibility state); every component in
// the tab's list gets positioned and painted.
void TabBarWidget::paintTabComponents(QPainter &p,Tab& tab,Visibility visibility){


    QRect &rect=tab.rect;
    
    int x=rect.x();
    int end_x=rect.right();
    int y=0;

    for (int i=0; i < tab.components_list.size();i++){
        Component* components=tab.components_list[i];

        if(components->isHidden())continue;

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

        else if (side==ComponentSide::Right){
            
            end_x -= m_style.metrics.paddingLeftRight;
            end_x -= size.width();
            
            QRect rect_c=QRect(end_x,y,size.width(),size.height());
            components->setRect(rect_c);
            components->paint(p);

        }
    }

    for (int i=0; i < m_sharedTabComponents.size();i++){
        
        Component* components=m_sharedTabComponents[i];
        if(components->isHidden())continue;

        ComponentSide side=components->getComponentSide();

        QSize size=components->getSize();

        y=((rect.y()+rect.height())/2)-(size.height() / 2);

        //if (!tab.selected && !tab.hovered){continue;}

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





// Finds which tab (if any) contains the given x coordinate. Tabs are laid
// out left-to-right with strictly increasing x, so their positions are
// already sorted — this lets us binary search instead of a linear scan.
TabId TabBarWidget::tabHitTest(int mouseX) const
{
    //tab pos (x or end_x) is already strored in sorted way
    //applied binary search for find Tab using mouseX pos
    if (m_tabs.empty())
        return InvalidTabId;

    int x, end_x ,width;
    // Only tabs in [m_firtsVisibleTabIndex, m_lastVisibleTabIndex] have
    // rects that reflect the current scroll offset - anything outside
    // that range is stale (see layoutVisibleTabsOnly();), so searching the full
    // m_tabs array here would risk matching a stale offscreen rect
    // instead of finding nothing, or missing the real hit.
    int low = m_firtsVisibleTabIndex;
    int high = m_lastVisibleTabIndex;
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
    return InvalidTabId;
}



// Finds the component (if any) under mousePos within the given tab, checking
// shared components (e.g. close button) first, then the tab's own
// components. Components are only hit-testable while their tab is selected
// or hovered (matching paint/visibility rules), and only if the component
// itself reports isClickable().
Component* TabBarWidget::tabComponentsHitTest(QPoint mousePos,TabId tab_id) {

    const auto &tab=m_tabs_hash[tab_id];
    const QRect &rect=tab->rect;
    
    if (tab->animating){
        return nullptr;}
        
    if (!tab->selected && !tab->hovered){
        return nullptr;
    }

    
    for (int i=0; i < m_sharedTabComponents.size(); ++i){
        Component* component=m_sharedTabComponents[i];

        if (component->isHidden()){
            continue;                                                               
        } 
        QRect rect_c=component->getRect();
        rect_c.translate(rect.x(),rect.y());   
        if (rect_c.contains(mousePos) && component->isClickable()){
            return component;

        }
    }
        
    for (int i=0; i < tab->components_list.size();++i){
        Component* component=tab->components_list[i];
        if (component->isHidden()) continue;

        QRect rect_c=component->getRect();
        rect_c.translate(rect.x(),rect.y());   
        if (rect_c.contains(mousePos) && component->isClickable()){
            return component;
        }
        
    }
    return nullptr;
}

// Drives tab reordering by drag. Called continuously while the mouse moves
// during a left-button drag (once it clears the drag threshold in
// mouseMoveEvent). Two phases:
//   1) m_movingTab already set: the drag is in progress — figure out which
//      side of the tab under the cursor we're closer to and show/update the
//      drop-position indicator accordingly (no actual reordering yet).
//   2) m_movingTab not yet set: this is the first move past the threshold —
//      pull the selected tab out of m_tabs so it stops taking part in
//      normal layout/paint while being dragged (it's still drawn separately
//      via the drop indicator until placeMovingTab() reinserts it).
void TabBarWidget::processTabMove()
{
    if (m_movingTab){
       
         
        direction=DirectionNone;

        if ((m_mousePos.x() >= ViewPortLeft) && (m_mousePos.x() <= AutoScrollEdgeWidth)){
            direction=DirectionLeft;
            m_tabPlaceIndicatorRect.moveLeft(ViewPortLeft);
            m_indicatorColor=m_style.colors.autoScrollEdgeIndicatore;

            m_autoTabScrollTimer->start(AutoScrollInterval);
            return;
        }   
        
        else if ((m_mousePos.x() >= (m_viewPortRight - AutoScrollEdgeWidth))
            && (m_mousePos.x() <= m_viewPortRight)
            ){
            direction=DirectionRight;

            m_tabPlaceIndicatorRect.moveLeft(m_viewPortRight - m_style.metrics.tabSpacing);
            m_indicatorColor=m_style.colors.autoScrollEdgeIndicatore;
        
            m_autoTabScrollTimer->start(AutoScrollInterval);
            return;
        }

        else {
            m_autoTabScrollTimer->stop();
            direction=DirectionNone;
        }



        int id= tabHitTest(m_mousePos.x());
        
        if (! isValidTabId(id))return;
        //under mouse tab
        auto &tab=m_tabs_hash[id];
        QRect& rect=tab->rect;


        int middleX=(rect.x()+rect.right())/2;
        
        QRect indicatore_rect=rect;
        
        // Cursor is left of the hovered tab's midpoint -> drop before it;
        // otherwise -> drop after it. This decides both where the visual
        // indicator sits and the eventual insertion index.
        if (middleX > m_mousePos.x()){
            indicatore_rect.setX(rect.x()-m_style.metrics.tabSpacing);    
            m_movingTabPlaceIndex=tab->index;
        
        }
        else {
            indicatore_rect.setX(rect.right()+1);    
            m_movingTabPlaceIndex=tab->index+1;
        }
        indicatore_rect.setWidth(m_style.metrics.tabSpacing);
        
        // Only force a full repaint when the indicator actually moved to a
        // new x; otherwise just repaint its (unchanged) rect below.
        if (m_tabPlaceIndicatorRect.x()!=indicatore_rect.x()){

            update();
            m_tabPlaceIndicatorRect=indicatore_rect;
        }

        m_indicatorColor=m_style.colors.placeTabIndicatore;
        
        update(indicatore_rect);


        return;
    }

    // Older approach (kept for reference): move the selected tab's rect
    // directly by the mouse delta instead of detaching it into m_movingTab.
    //QRect oldRect = m_selectedTab->rect;
    //int deltaX = m_mousePos.x() - m_mouseLeftPressedPos.x();
    //m_mouseLeftPressedPos = m_mousePos;

    //m_selectedTab->rect.moveLeft(m_selectedTab->rect.x() + deltaX);
    
    //m_movingTab=m_selectedTab;
    
    // First move past the drag threshold: detach the selected tab from
    // m_tabs/m_tabs_hash into m_movingTab so the remaining tabs re-flow to
    // fill the gap; the detached tab is reinserted by placeMovingTab() on
    // mouse release.

    m_movingTab = std::move(m_tabs[m_selectedTab->index]);
    m_tabs.erase(m_tabs.begin()+m_movingTab->index);
    m_tabs_hash.remove(m_movingTab->id);
    m_selectedTab=nullptr;
    m_movingTab->selected=false;
    
    processTabMove();
    updateTabIndexes(m_movingTab->index);
    layoutVisibleTabsOnly();

    update();
    
}

void TabBarWidget::autoTabScrollWhenTabMoving(){

    m_scrollAmount=5;
    if (direction == DirectionLeft){
        scrollTabs(DirectionLeft);
    }
    
    if (direction==DirectionRight){
        scrollTabs(DirectionRight);
    }

    if(direction==DirectionNone){
        m_autoTabScrollTimer->stop();
    }
    m_scrollAmount=ScrollAmount;

}

void TabBarWidget::mouseMoveEvent(QMouseEvent *event)
{
    m_mousePos=event->pos();
    
    if (m_isMouseLeftPressed){

        // Manhattan-distance drag threshold: ignore tiny jitters right after
        // the press and only treat it as an intentional drag once the
        // cursor has moved far enough from where the button went down.
        const int distance =
            std::abs(m_mousePos.x() - m_mouseLeftPressedPos.x()) +
            std::abs(m_mousePos.y() - m_mouseLeftPressedPos.y());


        if (distance < DragThreshold)
            return;

        // A drag is happening: cancel the pending hover-detection debounce
        // (dragging shouldn't trigger hover processing) and drive reordering.
        m_debouncerMouseMove->stop();
        processTabMove();

        return;
    }

    // Not dragging: debounce hover/tooltip processing so it doesn't run on
    // every single mouse-move event, only once movement settles.
    m_debouncerMouseMove->start();
}


// Reinserts the tab that was detached in processTabMove() at the drop index
// computed while dragging (m_movingTabPlaceIndex), re-selects it, and clears
// all drag-related state. Called on mouse release.
void TabBarWidget::placeMovingTab(){
    m_autoTabScrollTimer->stop();
    
    if (!m_movingTab){
        return;
    }

    if (m_movingTabPlaceIndex >= 0){

        int id=m_movingTab->id;
        m_tabs.insert(m_tabs.begin() + m_movingTabPlaceIndex,std::move(m_movingTab));

        m_tabs_hash[id] = &* m_tabs[m_movingTabPlaceIndex];        

        setTabSelectedAndNotify(id,false);

        m_movingTab=nullptr;
        m_tabPlaceIndicatorRect=QRect();
        updateTabSize(* m_tabs[m_movingTabPlaceIndex]);
        //layoutTabs(m_movingTabPlaceIndex);
        renderTabToPixmap( m_tabs[m_movingTabPlaceIndex]->id);

        layoutVisibleTabsOnly();
        update();
        m_movingTabPlaceIndex=-1;
        updateTabIndexes();
    
    }
    else {
        m_movingTabPlaceIndex=m_movingTab->index;
        int id=m_movingTab->id;
        m_tabs.insert(m_tabs.begin() + m_movingTabPlaceIndex,std::move(m_movingTab));

        m_tabs_hash[id] = &* m_tabs[m_movingTabPlaceIndex];        

        setTabSelectedAndNotify(id,false);

        m_movingTab=nullptr;
        m_tabPlaceIndicatorRect=QRect();
        updateTabSize(* m_tabs[m_movingTabPlaceIndex]);
        renderTabToPixmap( m_tabs[m_movingTabPlaceIndex]->id);

        //layoutTabs(m_movingTabPlaceIndex);
        layoutVisibleTabsOnly();
        update();
        m_movingTabPlaceIndex=-1;
        updateTabIndexes();


    }
}


// Debounced hover-detection: runs once mouse movement settles (see the
// debouncer set up in the constructor / restarted in mouseMoveEvent).
// Updates which component is mouse-over'd (firing enter/leave callbacks)
// and which tab is hovered.
void TabBarWidget::processMouseMove(){

    int id = tabHitTest(m_mousePos.x());

    if (isValidTabId(id)){
        processTabEnter(id);
    }
    else {
        processTabLeave();
        return;
    }

    Component* component=tabComponentsHitTest(m_mousePos,id);
    if(component){
        processComponentEnter(component, id);
    }
    else {
        processComponentLeave(id);
    }

}



void TabBarWidget::mousePressEvent(QMouseEvent *event)
{
    int id = tabHitTest(event->pos().x());
    
    if (! isValidTabId(id))return;

    Component* component=tabComponentsHitTest(m_mousePos,id);
    if (component){
        //component->whenPressed(id,component);

        component->flipToggleState();
        onComponentPressed(id, component);
        
        return;
    }

    setTabSelectedAndNotify(id);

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

    m_debouncerMouseMove->stop();
        //m_hoveredTab->hovered = false;
        //updateTabSize(*m_hoveredTab);
    processTabLeave();
    QApplication::setOverrideCursor(Qt::ArrowCursor);

}

void TabBarWidget::scrollTabs(int direction)
{
    const int oldScrollOffset = m_scrollOffset;

    m_scrollOffset += direction * m_scrollAmount;
    m_scrollOffset = qMax(0, m_scrollOffset);

    m_scrollValue = oldScrollOffset - m_scrollOffset;

    if (m_hoveredTab) {
        clearHoveredTab();
    }

    layoutVisibleTabsOnly();
    m_scrollValue = 0;

    update();
}

void TabBarWidget::wheelEvent(QWheelEvent *event)
{
    direction=DirectionNone;
    if (event->angleDelta().y() > 0) {
        scrollTabs(DirectionLeft);
    }
    else if (event->angleDelta().y() < 0) {
        scrollTabs(DirectionRight);
    }
    
}


void TabBarWidget::resizeEvent(QResizeEvent *event){
    m_viewPortRight = width();
    layoutVisibleTabsOnly();
    update();
}
