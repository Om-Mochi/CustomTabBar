#include "TabBar/TabBarWidget.h"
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
#include <memory>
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


Tab::Tab(){
    initAnimator();
}

void Tab::initAnimator(){
    animator=std::make_unique<TabAnimator>();
    animator->setTargetObj<Tab>(this);
}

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
            
    m_scrollButtonDebouncer=new QTimer(this);
    m_scrollButtonDebouncer->setSingleShot(true);
    m_scrollButtonDebouncer->setInterval(MouseMoveInterval);
    
    connect(m_scrollButtonDebouncer, &QTimer::timeout,
            this, &TabBarWidget::showAndAnimateScrollButtons);
    
    
    m_autoTabScrollTimer=new QTimer(this);
    m_autoTabScrollTimer->setInterval(AutoScrollIntervalNormal);
    
    connect(m_autoTabScrollTimer, &QTimer::timeout,
            this, &TabBarWidget::autoTabScrollWhenTabMoving);

        
}


/**
 * @details Implementation notes:
 * - The tab's index is provisional (current size); layoutVisibleTabsOnly() assigns the real one.
 * - Order of work: create components, register in m_tabs_hash, compute visibility and size,
 *   render the pixmap, lay out, then move the tab into m_tabs.
 */
TabId TabBarWidget::addTab(const QString &title, const QIcon &icon)
    {

    auto tab = std::make_unique<Tab>();
    TabId id=m_nextId++;
    tab->id = id;

    // Icon is optional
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
    
    renderTabToPixmap(tab->id);
    layoutVisibleTabsOnly();
    
    m_tabs.push_back(std::move(tab));
    update();
    //limitedPaint(m_tabs.size() - 1);
    
    return id;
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

void TabBarWidget::setTabBarStyle(const TabBarStyle& style){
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


void TabBarWidget::insertTab(Tab* tab,int index){

    ///

}


bool TabBarWidget::isValidTabId(TabId id){
    if (id < InvalidTabId) return true;
    else return false;
}

    
bool TabBarWidget::isTabSelected(const TabId tab_id){
    if(tab_id==getSelectedTabId())return true;
    else return false;
}

bool TabBarWidget::isTabHovered(const TabId tab_id){
    if(tab_id==getHoveredTabId())return true;
    else return false;
}


void TabBarWidget::setTabSelectedAndNotify(TabId id,bool update_paint){
    setTabSelected(id);
    emit whenTabSelected(id,this);
}


/**
 * @details Implementation notes:
 * - @c current_w is measured before the state change and @c target_w after it
 *   (updateComponentShowOrHideState() + updateTabSize()), then animateTab() interpolates between them.
 * - A running animation of the tab is stopped and discarded first.
 */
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
        stopAnimateIfTabAnimating(*m_selectedTab);
        
        m_selectedTab->selected=true;
        updateComponentShowOrHideState(m_selectedTab->id);
        updateTabSize(*m_selectedTab);
        int target_w=m_selectedTab->rect.width();
        
        //updateComponentShowOrHideState(m_selectedTab->id);
        //updateTabSize(*m_selectedTab);
        //m_selectedTab->selected=true;

        animateTab(*m_selectedTab,current_w,target_w,&TabBarWidget::onAnimationFinish);
        
        //updateTabSize(*tabPtr);
        //updateVisibleTabSizes();
        //renderTabToPixmap(id);

        //layoutVisibleTabsOnly();
        //update();

    }
      
}

/**
 * @details Implementation notes:
 * - To get both widths the tab is briefly treated as selected (current width) and then as
 *   unselected (target width); the final state is unselected.
 * - The animation only runs if the tab is inside the visible range.
 * - adjustVisibleLayoutOnTabSizeChange() compensates for the width change.
 */
void TabBarWidget::clearSelectedTab(){
    if (!m_selectedTab)return;


    stopAnimateIfTabAnimating(*m_selectedTab);
    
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
        animateTab(*m_selectedTab,current_w,target_w,&TabBarWidget::onAnimationFinish);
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


void TabBarWidget::setTabHoveredAndNotify(TabId id,bool update_paint){
    setTabHovered(id,update_paint);
    Tab* tabPtr=getTabById(id);

    if (!tabPtr->selected){
        emit whenTabHovered(tabPtr->id,this);
    }
}


/**
 * @details Implementation notes:
 * - Same width-measuring technique as setTabSelected(): measure with hovered = true, measure
 *   with hovered = false, then set hovered = true again and animate from the old to the new width.
 */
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
        animateTab(*m_hoveredTab,current_w,target_w,&TabBarWidget::onAnimationFinish);
        //layoutVisibleTabsOnly();
        //update();
    }
    
}


/**
 * @details Implementation notes:
 * - Measures the hovered width, then the normal width, animates between them and emits
 *   whenTabHovereLeave() before dropping m_hoveredTab.
 */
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


        animateTab(*m_hoveredTab,current_w,target_w,&TabBarWidget::onAnimationFinish);

        //renderTabToPixmap(m_hoveredTab->id);
        //layoutVisibleTabsOnly();
        //update();
        emit whenTabHovereLeave(m_hoveredTab->id,this);
        m_hoveredTab=nullptr;
    }
    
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



void TabBarWidget::onComponentMouseEnter(TabId id,Component* component){
    emit whenComponentMouseEnter(this,id, component);
}

void TabBarWidget::onComponentPressed(TabId id,Component* component){
    emit whenComponentPressed(this,id, component);
}

void TabBarWidget::onComponentMouseLeave(TabId id,Component* component){
    emit whenComponentMouseLeave(this,id, component);
}

/**
 * @brief Slot for each animation step: applies the animated width to the tab and re-lays out.
 * @details Implementation notes:
 * - The tab is found through @c val.tabIndex, the index captured when the animation started.
 * - Each step sets the tab width, re-renders the pixmap and re-lays out the strip so
 *   neighbouring tabs follow the animated width.
 */
void TabBarWidget::onAnimationSteps(AnimationValues& val,TabAnimator* animator){    
    auto tab=animator->getTarget<Tab>();
    tab->rect.setWidth(val.currentValue);
    renderTabToPixmap(tab->id);
    layoutVisibleTabsOnly();
    update();
}

void TabBarWidget::stopAnimateIfTabAnimating(Tab& tab){

    if(!tab.animating)return;
    tab.animating=false;
    tab.animator->stop();
    tab.animator.reset();
}


void TabBarWidget::onAnimationFinish(AnimationValues& val,TabAnimator* animator){
    auto tab=animator->getTarget<Tab>();
    tab->animating = false;
    tab->animator.reset();                
    
    updateComponentShowOrHideState(tab->id);
    updateTabSize(*tab);
    renderTabToPixmap(tab->id);
    update();
                
}

/**
 * @brief Starts a width animation for a tab (ignored if it is already animating).
 * @details Implementation notes:
 * - Creates a fresh TabAnimator per animation and connects its step/finish signals to
 *   onAnimationSteps() / Callable().
 */
void TabBarWidget::animateTab(
    Tab &tab, int initial_w, int target_w,
    void (TabBarWidget::*onFinishSlot)(AnimationValues&,TabAnimator*),
    int step) {

    if (tab.animating) {
        return;
    }

    tab.initAnimator();
    AnimationValues anival;

    if (initial_w == target_w) {
    }

    // anival.currentOpacity=anma;
    anival.initialValue = initial_w;
    anival.targetValue = target_w;
    anival.currentValue = initial_w;
    anival.step = step;

    connect(tab.animator.get(), &TabAnimator::animationStep, this,
            &TabBarWidget::onAnimationSteps);

    connect(tab.animator.get(), &TabAnimator::whenAnimationFinish, this,
            onFinishSlot);


    tab.animating = true;
    tab.animator->startAnimate(anival);
}


void TabBarWidget::animateTab(
    Tab &tab, int initial_w, int target_w,
    std::function<void(AnimationValues&,TabAnimator*)>onFinishSlot,
    int step) {

    if (tab.animating) {
        return;
    }

    tab.initAnimator();
    AnimationValues anival;

    if (initial_w == target_w) {
    }

    // anival.currentOpacity=anma;
    anival.initialValue = initial_w;
    anival.targetValue = target_w;
    anival.currentValue = initial_w;
    anival.step = step;

    connect(tab.animator.get(), &TabAnimator::animationStep, this,
            &TabBarWidget::onAnimationSteps);

    connect(tab.animator.get(), &TabAnimator::whenAnimationFinish, this,
            onFinishSlot);

    tab.animating = true;
    tab.animator->startAnimate(anival);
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

/**
 * @details Implementation notes:
 * - Visibility rules: HoverAndActivated = hovered or selected; Activated = selected; Hover =
 *   hovered; Always = always; Manual = left alone (per-tab components only).
 * - Per-tab components are processed first, then the shared ones.
 */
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


/**
 * @details Implementation notes:
 * - width = padding + sum(component width + padding) over the visible components (per-tab,
 *   then shared). Hidden components get an empty rect.
 * - The new rect keeps the old x, uses y = 0 and the widget height. Hovered/selected tabs
 *   trigger layoutVisibleTabsOnly() because their width changed.
 */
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


/**
 * @details Implementation notes:
 * - The width of the removed tab plus the tab spacing is passed to
 *   adjustVisibleLayoutOnTabSizeChange() so the strip does not jump when a tab before the
 *   first visible one disappears.
 * - Erasing from m_tabs destroys the Tab (and its animator).
 */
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

    updateComponentShowOrHideState(tabPtr->id);
    tabPtr->mouseTracking=false;
    animateTab(*tabPtr,tabWidth,0,&TabBarWidget::onRemoveAnimationFinish);
}

void TabBarWidget::onRemoveAnimationFinish(AnimationValues& val,TabAnimator* animator){
    auto tab=animator->getTarget<Tab>();
    removeTabPermenent(*tab,val.initialValue);
}


void TabBarWidget::removeTabPermenent(Tab& tab,int tabWidth){
    
    TabId id=tab.id;
    int index=tab.index;
    m_tabs.erase(m_tabs.begin() + index);   
    m_tabs_hash.remove(id);

    for (int i=index;i< m_tabs.size();++i){
        index=i;
    }
    
    tabWidth+=m_style.metrics.tabSpacing;
    adjustVisibleLayoutOnTabSizeChange(tab.index,tabWidth);
    layoutVisibleTabsOnly();
    update();
}

/**
 * @details Implementation notes:
 * - Does nothing if the first visible tab lies before @p source_tab_index (it is not affected).
 * - Otherwise the first visible tab is shifted left by @p width_diff and the next layout pass
 *   places every following tab relative to it.
 */
//Keep the visible layout aligned when a tab before the first visible tab changes size.
void TabBarWidget::adjustVisibleLayoutOnTabSizeChange(int source_tab_index,int width_diff){

    if (m_firtsVisibleTabIndex < 0 || m_firtsVisibleTabIndex < source_tab_index || m_tabs.empty()){
        return;
    }

    auto& tab=m_tabs[m_firtsVisibleTabIndex];
    tab->rect.moveLeft(tab->rect.x() - width_diff);
}


/**
 * @details Implementation notes:
 * - Layout is incremental: rects are modified in place, and m_scrollValue is the pixel delta of
 *   the scroll step currently being applied.
 * - Step 1: shift the first visible tab by m_scrollValue. If it no longer covers the left edge,
 *   either pull the previous tab in (scrolling left) or advance m_firtsVisibleTabIndex (scrolling right).
 * - Step 2: clamp the last-visible index and set the "out of viewport" indicator color when the
 *   strip ends before the right edge.
 * - Step 3: place tabs one after another, separated by the style's tab spacing, until one
 *   crosses the right viewport edge; update m_lastVisibleTabIndex and Tab::index on the way.
 * - With no tabs both visible indexes are reset to -1.
 */
void TabBarWidget::layoutVisibleTabsOnly(){

    if (m_tabs.empty()){
        m_firtsVisibleTabIndex = -1 ;
        m_lastVisibleTabIndex = -1 ;   
        return;
    }

    int x=ViewPortLeft;
    int total_tabs=static_cast<int>(m_tabs.size());
    
    
    if(m_lastVisibleTabIndex < 0){
        m_needScrolling=false;
        m_firtsVisibleTabIndex = 0;
        m_lastVisibleTabIndex = total_tabs-1;
    }


    auto& firstVisibleTab=m_tabs[m_firtsVisibleTabIndex];
    QRect fvtRect=firstVisibleTab->rect;
    
    fvtRect.setX(firstVisibleTab->rect.x() + m_scrollValue);
    fvtRect.setRight(firstVisibleTab->rect.right() + m_scrollValue); 
    
    if (((fvtRect.x()-m_style.metrics.tabSpacing) <= ViewPortLeft) && (ViewPortLeft < fvtRect.right())){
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


    // Not scrolled: the first tab always starts at the viewport's left edge.
    if ((m_firtsVisibleTabIndex == 0) && (m_scrollOffset == 0)){
        m_tabs[0]->rect.moveLeft(ViewPortLeft);
        m_scrollValue = 0;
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
            m_needScrolling=true;   
            break;
        }

        x+=tab->rect.width();
        //tab->rect.setRight();
    }

    
}



/**
 * @details Implementation notes:
 * - Tab at or before the first visible one: it becomes the first visible tab at x = 0.
 * - Tab at or after the last visible one: the strip is scrolled right step by step (scrollTabs())
 *   until the tab is placed inside the viewport.
 */
void TabBarWidget::adjustTabScrollOnTabSelection(Tab& target_tab){
    if (target_tab.index <= m_firtsVisibleTabIndex){

        target_tab.rect.moveLeft(ViewPortLeft);
        m_firtsVisibleTabIndex=target_tab.index;
    }

    else if(target_tab.index >= m_lastVisibleTabIndex){
        //m_lastVisibleTabIndex=0;
        target_tab.rect.moveLeft(ViewPortLeft);

        for (int i=m_lastVisibleTabIndex;i<=target_tab.index;++i){
            scrollTabs(DirectionRight);

            if((target_tab.rect.x()==ViewPortLeft) || (target_tab.rect.right()>m_viewPortRight)){
                i=0;
            }
            else {
                i=m_lastVisibleTabIndex;        
            }
        }   

    }

}

void TabBarWidget::processTabEnter(TabId tab_id){

    setTabHoveredAndNotify(tab_id);
    QApplication::setOverrideCursor(Qt::PointingHandCursor);
}


/**
 * @brief Handles the pointer leaving all tabs.
 * @details Implementation notes:
 * - Sends a component-leave for the hovered and the selected tab, clears the hover state and
 *   resets the cursor to the arrow cursor.
 */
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


/**
 * @brief Makes the given component the mouse-over component.
 * @details Implementation notes:
 * - Ignored when the component is already flagged as mouse-over.
 * - The previously entered component (m_mouseOveredComponent) is left first, so there is at
 *   most one mouse-over component at a time.
 */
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


/**
 * @details Implementation notes:
 * - The tab rect is temporarily moved to x = 0 so painting happens in pixmap-local coordinates,
 *   then restored. Component rects set during painting are therefore tab-local; hit tests
 *   translate them by the tab's position (see tabComponentsHitTest()).
 * - The pixmap is transparent and has the tab's current size.
 */
void TabBarWidget::renderTabToPixmap(TabId tabId)
{
    if (!isValidTabId(tabId))
        return;

    auto tab = getTabById(tabId);
    auto back_rect=tab->rect;
    
    // Pixmap-local coordinates: the tab must be drawn at x = 0 here (NOT ViewPortLeft).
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

    paintScrollButton(p);

    if (m_movingTab && (!m_tabPlaceIndicatorRect.isNull())){
        p.fillRect(m_tabPlaceIndicatorRect,m_indicatorColor);
        
    }
}



/**
 * @details Implementation notes:
 * - Order: fill background, paint components, paint border.
 * - State priority: hovered, then selected, then normal.
 */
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


void TabBarWidget::paintTabBorder(QPainter&p,const QRect &rect,const QColor &color){
    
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


/**
 * @details Implementation notes:
 * - @c x grows with every left component, @c end_x shrinks with every right component.
 * - Each component's rect is stored with setRect() right before it is painted.
 */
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



/**
 * @details Implementation notes:
 * - Binary search between m_firtsVisibleTabIndex and m_lastVisibleTabIndex; tab spans are
 *   inclusive of both end pixels.
 */
TabId TabBarWidget::tabHitTest(int mouseX) const
{

    if (m_tabs.empty())
        return InvalidTabId;

    int x, end_x ,width;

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


/**
 * @details Implementation notes:
 * - Returns nullptr for animating tabs and for tabs that are neither hovered nor selected.
 * - Component rects are tab-local, so they are translated by the tab's top-left before the
 *   contains() test. A component must be visible and clickable to be hit.
 */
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




/**
 * @details Implementation notes:
 * - Left button held: once the Manhattan distance from the press point reaches DragThreshold the
 *   debounce timer is stopped and processTabMove() runs on every move.
 * - Otherwise the debounce timer is (re)started and processMouseMove() runs when it fires.
 */
void TabBarWidget::mouseMoveEvent(QMouseEvent *event)
{
    m_mousePos=event->pos();
    
    if (m_isMouseLeftPressed){


        const int distance =
            std::abs(m_mousePos.x() - m_mouseLeftPressedPos.x()) +
            std::abs(m_mousePos.y() - m_mouseLeftPressedPos.y());


        if (distance < DragThreshold)
            return;

        m_debouncerMouseMove->stop();
        processTabMove();

        return;
    }


    m_debouncerMouseMove->start();
}

/**
 * @brief Debounced hover handling for tabs and their components.
 * @details Implementation notes:
 * - Order: hit-test tab, hover it (or process tab leave and stop), then hit-test the components
 *   inside that tab and send enter/leave to the matching component.
 */
void TabBarWidget::processMouseMove(){

    if(m_leftScrollBtn.getRect().contains(m_mousePos)){
        if (!m_leftScrollBtn.isMouseOver()){
            m_leftScrollBtn.setMouseOver(true);
            animateScrollButtonShow(true,&m_leftScrollBtn);
        }
        clearHoveredTab();
        return;
    }
    else {
        if(m_leftScrollBtn.isMouseOver()){
            m_leftScrollBtn.setMouseOver(false);
            animateScrollButtonHide(true,&m_leftScrollBtn);
        }
    }
    
    if(m_rightScrollBtn.getRect().contains(m_mousePos)){
        if (!m_rightScrollBtn.isMouseOver()){
            m_rightScrollBtn.setMouseOver(true);
            animateScrollButtonShow(true,&m_rightScrollBtn);
        }
        clearHoveredTab();
        return;
    }
    else {
        if(m_rightScrollBtn.isMouseOver()){
            m_rightScrollBtn.setMouseOver(false);
            animateScrollButtonHide(true,&m_rightScrollBtn);
        }
    }


    int id = tabHitTest(m_mousePos.x());

    if (isValidTabId(id)){
        auto tab=getTabById(id);
        if (!tab->mouseTracking)return;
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


/**
 * @details Implementation notes:
 * - First call of a drag (m_movingTab is null): the selected tab is moved out of m_tabs and
 *   m_tabs_hash, indexes are renumbered, and the function re-enters itself to position the indicator.
 * - Later calls: near the left/right edge (AutoScrollEdgeWidth) the auto-scroll timer is started and
 *   the indicator is pinned to that edge; elsewhere the tab under the pointer is found, and the
 *   drop index is its index (pointer in the left half) or index + 1 (right half).
 * - m_movingTabPlaceIndex is unchanged while auto-scrolling or when the pointer is not over a tab.
 */
void TabBarWidget::processTabMove()
{

    if (!m_movingTab){
        
        //stopAnimateIfTabAnimating(*m_tabs[m_selectedTab->index]);
        animateTab(*m_selectedTab,m_selectedTab->rect.width(),0,
        [this](AnimationValues& val,TabAnimator* animator){
            auto tab=animator->getTarget<Tab>();
            m_movingTab = std::move(m_tabs[tab->index]);
            
            m_tabs.erase(m_tabs.begin()+m_movingTab->index);
            m_tabs_hash.remove(m_movingTab->id);
            m_selectedTab=nullptr;
            m_movingTab->selected=false;
            
            tab->animating = false;
            tab->animator.reset();  

            processTabMove();
            updateTabIndexes(m_movingTab->index);
            layoutVisibleTabsOnly();   
            update();
        },AnimConsts::AnimationStepHigh);

        return;
    }

    //m_leftScrollBtn.setVisible(false);
    //m_rightScrollBtn.setVisible(false);
    animateScrollButtonHide(false,&m_leftScrollBtn);
    animateScrollButtonHide(false,&m_rightScrollBtn);


    m_direction=DirectionNone;

    if ((m_mousePos.x() >= ViewPortLeft) && (m_mousePos.x() <= (ViewPortLeft + AutoScrollEdgeWidth))){
        m_direction=DirectionLeft;
        m_tabPlaceIndicatorRect.moveLeft(ViewPortLeft);
        m_indicatorColor=m_style.colors.autoScrollEdgeIndicatore;

        m_autoTabScrollTimer->start(AutoScrollIntervalNormal);
        return;
    }   
    
    else if ((m_mousePos.x() >= (m_viewPortRight - AutoScrollEdgeWidth))
        && (m_mousePos.x() <= m_viewPortRight)
        ){
        m_direction=DirectionRight;

        m_tabPlaceIndicatorRect.moveLeft(m_viewPortRight - m_style.metrics.tabSpacing);
        m_indicatorColor=m_style.colors.autoScrollEdgeIndicatore;
    
        m_autoTabScrollTimer->start(AutoScrollIntervalNormal);
        return;
    }

    else {
        m_autoTabScrollTimer->stop();
        m_direction=DirectionNone;
    }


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

    m_indicatorColor=m_style.colors.placeTabIndicatore;
    
    update(indicatore_rect);
}



/**
 * @details Implementation notes:
 * - Stops auto-scroll. The tab is inserted at m_movingTabPlaceIndex; if no drop index was chosen
 *   it goes back to its original index.
 * - The tab is re-registered in m_tabs_hash, selected (whenTabSelected() is emitted), resized,
 *   re-rendered and the whole strip is re-indexed.
 */
void TabBarWidget::placeMovingTab(){
    m_autoTabScrollTimer->stop();
    
    if (!m_movingTab){
        return;
    }
    
    if (m_movingTabPlaceIndex >= 0){

        int id=m_movingTab->id;
        m_tabs.insert(m_tabs.begin() + m_movingTabPlaceIndex,std::move(m_movingTab));
        m_movingTab=nullptr;

        m_tabs_hash[id] = &* m_tabs[m_movingTabPlaceIndex];     


        if(m_movingTabPlaceIndex==0){
            m_tabs[m_movingTabPlaceIndex]->rect.moveLeft(ViewPortLeft);
        }
        //setTabSelectedAndNotify(id,false);

        setTabSelected(id,false);
        updateComponentShowOrHideState(id);
        m_tabPlaceIndicatorRect=QRect();
        updateTabSize(* m_tabs[m_movingTabPlaceIndex]);
        //updateTabIndexes();
        
        animateTab(*m_tabs[m_movingTabPlaceIndex],0,m_tabs[m_movingTabPlaceIndex]->rect.width(),
        [this](AnimationValues& val,TabAnimator* animator){
            auto tab= animator->getTarget<Tab>();
            tab->animating = false;
            tab->animator.reset();  
            
            renderTabToPixmap( tab->id);

            m_movingTabPlaceIndex=-1;
        },AnimConsts::AnimationStepHigh);
    }
    //defult place
    else {
        m_movingTabPlaceIndex=m_movingTab->index;
        int id=m_movingTab->id;
        m_tabs.insert(m_tabs.begin() + m_movingTabPlaceIndex,std::move(m_movingTab));

        m_tabs_hash[id] = &* m_tabs[m_movingTabPlaceIndex];        


        setTabSelected(id,false);
        updateComponentShowOrHideState(id);

        m_tabPlaceIndicatorRect=QRect();
        updateTabSize(* m_tabs[m_movingTabPlaceIndex]);
        //updateTabIndexes();
        
        animateTab(*m_tabs[m_movingTabPlaceIndex],0,m_tabs[m_movingTabPlaceIndex]->rect.width(),
        [this](AnimationValues& val,TabAnimator* animator){
            auto tab=animator->getTarget<Tab>();
            tab->animating = false;
            tab->animator.reset();  
            
            renderTabToPixmap( tab->id);

            m_movingTabPlaceIndex=-1;
        },AnimConsts::AnimationStepHigh);

    }

    m_leftScrollBtn.setVisible(true);
    m_rightScrollBtn.setVisible(true);
    animateScrollButtonShow(false,&m_leftScrollBtn);
    animateScrollButtonShow(false,&m_rightScrollBtn);
    layoutVisibleTabsOnly();
    updateTabIndexes();
    update();
}

/**
 * @brief Timer callback that scrolls while a dragged tab rests at an edge.
 * @details Implementation notes:
 * - Uses a smaller step (5 px) than normal wheel scrolling and restores ScrollAmount afterwards;
 *   the timer stops itself when @c direction becomes DirectionNone.
 */
void TabBarWidget::autoTabScrollWhenTabMoving(){

    m_scrollAmount=5;
    if (m_direction == DirectionLeft){
        scrollTabs(DirectionLeft);
    }
    
    if (m_direction==DirectionRight){
        scrollTabs(DirectionRight);
    }

    if(m_direction==DirectionNone){
        m_autoTabScrollTimer->stop();
    }
    m_scrollAmount=ScrollAmount;

}



/**
 * @brief Scrolls the tab strip by one step in the given direction.
 * @details Implementation notes:
 * - m_scrollOffset is clamped at 0; m_scrollValue = old offset - new offset is the signed delta
 *   consumed by layoutVisibleTabsOnly(), then reset to 0.
 */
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
    m_direction=DirectionNone;
    if (event->angleDelta().y() > 0) {
        scrollTabs(DirectionLeft);
    }
    else if (event->angleDelta().y() < 0) {
        scrollTabs(DirectionRight);
    }
    
}

/**
 * @details Implementation notes:
 * - Component hit-testing uses the last position stored by mouseMoveEvent() (m_mousePos).
 * - Pressing a component flips its toggle state and emits whenComponentPressed(); the press does
 *   not select the tab.
 */
void TabBarWidget::mousePressEvent(QMouseEvent *event)
{
    int auto_sc_interval=AutoScrollIntervalNormal;

    if(event->button() == Qt::LeftButton){
        auto_sc_interval=AutoScrollIntervalSlow;    
    }
    else if (event->button() == Qt::RightButton) {
        auto_sc_interval=AutoScrollIntervalFast;    
    }


    if (m_leftScrollBtn.isMouseOver()){
        m_leftScrollBtn.setPressed(true);
        m_direction=DirectionLeft;
        m_autoTabScrollTimer->start(auto_sc_interval);
        return;
    }

    if (m_rightScrollBtn.isMouseOver()){
        m_rightScrollBtn.setPressed(true);
        m_direction=DirectionRight;
        m_autoTabScrollTimer->start(auto_sc_interval);
        return;
    }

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

    if(m_leftScrollBtn.isPressed()){
        m_leftScrollBtn.setPressed(false);
        m_autoTabScrollTimer->stop();
    }
    if(m_rightScrollBtn.isPressed()){
        m_rightScrollBtn.setPressed(false);
        m_autoTabScrollTimer->stop();
    }

    if (event->button()==Qt::LeftButton){


        m_mouseLeftPressedPos=QPoint();
        m_isMouseLeftPressed=false;

        placeMovingTab();
        
    }
    update();
}


void TabBarWidget::leaveEvent(QEvent *event)
{
    //m_leftScrollBtn.setVisible(false);
    //m_rightScrollBtn.setVisible(false);
    m_scrollButtonDebouncer->stop();

    animateScrollButtonHide(false,&m_leftScrollBtn);
    animateScrollButtonHide(false,&m_rightScrollBtn);

    m_debouncerMouseMove->stop();
        //m_hoveredTab->hovered = false;
        //updateTabSize(*m_hoveredTab);
    processTabLeave();
    QApplication::setOverrideCursor(Qt::ArrowCursor);
    update();

}

void TabBarWidget::enterEvent(QEnterEvent*event){
    
    if (m_needScrolling){
        m_scrollButtonDebouncer->start();
    }
    //animateTab()
    update();

}

void TabBarWidget::resizeEvent(QResizeEvent *event){
    m_viewPortRight = width();
    m_rightScrollBtn.setX(m_viewPortRight - m_rightScrollBtn.getRect().width());
    layoutVisibleTabsOnly();
    update();
}

void TabBarWidget::animateScrollButtonShow(bool hover,ScrollButton *scrollBtn){

    AnimationValues anival;
    scrollBtn->initAnimator();

    // anival.currentOpacity=anma;
    if(hover){
        anival.initialValue = scrollBtn->getCurrentWidth();
        anival.targetValue = scrollBtn->getHoverWidth();
        anival.currentValue = anival.initialValue;
    }
    else {
        anival.initialValue = 0;
        anival.targetValue = scrollBtn->getDefultWidth();;
        anival.currentValue = anival.initialValue;
    }
    anival.step = AnimConsts::AnimationStepVeryLow;

    connect(scrollBtn->getAnimator(), &TabAnimator::animationStep, this,
            [this](AnimationValues& val,TabAnimator* animator){
                auto btn=animator->getTarget<ScrollButton>();
                if(btn==&m_leftScrollBtn){
                    btn->setCurrentWidth(val.currentValue);
                }else {
                    btn->setCurrentWidth(val.currentValue);
                    btn->setX(m_viewPortRight-val.currentValue);
                }
                
                update();
            });

    connect(scrollBtn->getAnimator(), &TabAnimator::whenAnimationFinish, this,
            [this](AnimationValues& val,TabAnimator* animator){
                //m_leftScrollBtn.getRect().setWidth(val.currentValue);
                auto btn=animator->getTarget<ScrollButton>();

                //m_rightScrollBtn.getRect().setWidth(val.currentValue);
                //m_rightScrollBtn.getRect().moveLeft(m_viewPortRight-val.currentValue);
                btn->getAnimator()->stop();
                btn->clearAnimator();
                update();
            });

    scrollBtn->getAnimator()->startAnimate(anival);

}

void TabBarWidget::animateScrollButtonHide(bool hover,ScrollButton *scrollBtn){

    AnimationValues anival;

    scrollBtn->initAnimator();
    // anival.currentOpacity=anma;

    if(hover){
        anival.initialValue = scrollBtn->getCurrentWidth();
        anival.targetValue = scrollBtn->getDefultWidth();
        anival.currentValue = anival.initialValue;

        }
    else {
        anival.initialValue = scrollBtn->getCurrentWidth();
        anival.targetValue = 0;
        anival.currentValue = anival.initialValue;
    }
    anival.step = AnimConsts::AnimationStepVeryLow;

    connect(scrollBtn->getAnimator(), &TabAnimator::animationStep, this,
            [this](AnimationValues& val,TabAnimator* animator){
                auto btn=animator->getTarget<ScrollButton>();
                if(btn==&m_leftScrollBtn){
                    btn->setCurrentWidth(val.currentValue);
                }else {
                    btn->setCurrentWidth(val.currentValue);
                    btn->setX(m_viewPortRight-val.currentValue);
                }
                
                update();
            });

    connect(scrollBtn->getAnimator(), &TabAnimator::whenAnimationFinish, this,
            [this](AnimationValues& val,TabAnimator* animator){
                //scrollBtn.getRect().setWidth(val.currentValue);
                auto btn = animator->getTarget<ScrollButton>();
                
                if(val.currentValue==0){

                    btn->setVisible(false);
                    btn->setVisible(false);
                } 
                //m_rightScrollBtn.getRect().setWidth(val.currentValue);
                //m_rightScrollBtn.getRect().moveLeft(m_viewPortRight-val.currentValue);
                btn->getAnimator()->stop();
                btn->clearAnimator();
                update();

            });
        scrollBtn->getAnimator()->startAnimate(anival);

}


void TabBarWidget::showAndAnimateScrollButtons(){
    m_leftScrollBtn.setVisible(true);
    m_rightScrollBtn.setVisible(true);
    animateScrollButtonShow(false,&m_leftScrollBtn);
    animateScrollButtonShow(false,&m_rightScrollBtn);
}

void TabBarWidget::paintScrollButton(QPainter&p){
    if(!m_leftScrollBtn.isVisible())return;

    p.fillRect(m_leftScrollBtn.getRect(),m_leftScrollBtn.getStyle().scrollButton);
    p.fillRect(m_rightScrollBtn.getRect(),m_rightScrollBtn.getStyle().scrollButton);

}


QRect& ScrollButton::getRect()                          {return m_rect;} 
bool ScrollButton::isVisible()                          {return m_visible;}
bool ScrollButton::isPressed()                          {return m_pressed;}
bool ScrollButton::isMouseOver()                        {return m_mouseOver;}
int ScrollButton::getHeight()                           {return m_height;}
int ScrollButton::getDefultWidth()                      {return m_defaultWidth;}
int ScrollButton::getCurrentWidth()                     {return m_currentWidth;}
int ScrollButton::getHoverWidth()                       {return m_hoverWidth;}
TabAnimator* ScrollButton::getAnimator()                {return m_animator.get();}
ScrollButtonStyle ScrollButton::getStyle()const         {return m_style;}


void ScrollButton::setRect(const QRect& rect)           {m_rect=rect;}
void ScrollButton::setX(int x)                          {m_rect.moveLeft(x);}
void ScrollButton::setY(int y)                          {m_rect.moveTop(y);}
void ScrollButton::setDefaultWidth(int w)               {m_defaultWidth=w;}
void ScrollButton::setHoverWitdh(int w)                 {m_hoverWidth=w;}
void ScrollButton::setStyle(ScrollButtonStyle& style)   {m_style=style;}

void ScrollButton::setPressed(bool enable){
    m_pressed=enable;
    if(enable){
        m_style.scrollButton=m_style.scrollButtonPress;
    }else {
        m_style.scrollButton=m_style.scrollButtonNormal;
    }
}
void ScrollButton::setVisible(bool enable){
    m_visible=enable;
    m_style.scrollButton=m_style.scrollButtonNormal;
    
}

void ScrollButton::setMouseOver(bool enable){
    m_mouseOver=enable;
    if(enable){
        m_style.scrollButton=m_style.scrollButtonHover;
    }else {
        m_style.scrollButton=m_style.scrollButtonNormal;
    }
}

void ScrollButton::setCurrentWidth(int w){
    m_rect.setWidth(w);
    m_currentWidth=w;}

void ScrollButton::initAnimator(){
    m_animator=std::make_unique<TabAnimator>();
    m_animator->setTargetObj<ScrollButton>(this);
}

void ScrollButton::clearAnimator(){
    if(!m_animator) return;
    m_animator->stop();
    // Called from inside the animator's own finish signal, so delete it safely after the emit returns.
    m_animator.release()->deleteLater();
}