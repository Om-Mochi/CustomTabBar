#include "TabBar/TabBarWidget.h"
#include "TabBar/TabBarStyle.h"
#include "TitleText.h"
#include "CustomButton.h"
#include "ComponentInterface.h"
#include "TabBar/TabAnimator.h"


#include <QPainter>
#include <QMouseEvent>
#include <QWheelEvent>
#include <asm-generic/errno.h>
#include <cstdarg>
#include <memory>
#include <qapplication.h>
#include <qcolor.h>
#include <qdebug.h>
#include <qevent.h>
#include <qfont.h>
#include <qglobal.h>
#include <qicon.h>
#include <qlist.h>
#include <qlogging.h>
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
#include <utility>
#include <vector>


TabBarStyle TabBarWidget::m_style=TabBarStyle();
ComponentType TabBarWidget::m_nextComponentType=20;


Tab::Tab(){
    initAnimator();
}

void Tab::initAnimator(){
    m_animator=std::make_unique<TabAnimator>();
    getAnimator()->setTargetObj<Tab>(this);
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
    m_autoTabScrollTimer->setInterval(TimerInterval30FPS);
    
    connect(m_autoTabScrollTimer, &QTimer::timeout,
            this, &TabBarWidget::autoTabScrollWhenTabMoving);

        
}


/**
 * @details Implementation notes:
 * - The tab's index is provisional (current size); layoutVisibleTabsOnly() assigns the real one.
 * - Order of work: create components, register in m_tabs_hash, compute visibility and size,
 *   render the pixmap, lay out, then move the tab into m_tabs.
 */
std::unique_ptr<Tab> TabBarWidget::createTab(const QString &title, const QIcon &icon)
    {

    auto tab=std::make_unique<Tab>();
    TabId id=m_nextId++;
    tab->setId(id);

    // Icon is optional
    if (!icon.isNull()){

        CustomButton* iconBtn=new CustomButton();
        iconBtn->m_icon=icon;

        iconBtn->setSize(QSize(18,18));
        iconBtn->setBgColor(QColor());
        iconBtn->setVisibility(Visibility::Always);
        iconBtn->setComponentSide(ComponentSide::Left);
        iconBtn->setComponentType(m_TabIconType);
        tab->getComponents().push_back(iconBtn);
        tab->setTabIcon(iconBtn);

    }

    TitleText* title_text=new TitleText();
    title_text->setText(title);
    title_text->setVisibility(Visibility::Always);
    title_text->setComponentSide(ComponentSide::Left);
    title_text->setComponentType(m_TitleTextType);

    tab->getComponents().push_back(title_text);
    tab->setTitleText(title_text);

    return tab;
} 

void TabBarWidget::addTab(std::unique_ptr<Tab> tab){

    tab->setIndex(m_tabs.size());
    auto id=tab->getId();   
    m_tabs_hash.insert(tab->getId(), tab.get());
    m_tabs.push_back(std::move(tab));
    

    auto _tab=getTabById(id);

    setTabSelected(_tab->getId(),false);
    updateComponentShowOrHideState(_tab->getId());
    updateTabSize(*_tab);
    //renderTabToPixmap(_tab->getId());
    //layoutVisibleTabsOnly();
    //update();
    animateTab(*_tab, 0, _tab->getRect().width(),
               &TabBarWidget::onAnimationFinish, AnimConsts::AnimationStepHigh);

}


void TabBarWidget::insertTab(std::unique_ptr<Tab> tab, int index)
{
    if (index < 0 || index > static_cast<int>(m_tabs.size()))return;
    if (!isValidTabId(tab->getId()))return;
    tab->setIndex(index);   
    m_tabs_hash.insert(tab->getId(), tab.get());
    m_tabs.insert(m_tabs.begin() + index,std::move(tab));
    updateTabIndexes(index);
    auto _tab=getTabByIndex(index);
    
    setTabSelected(_tab->getId(),false);
    updateComponentShowOrHideState(_tab->getId());
    updateTabSize(*_tab);
    renderTabToPixmap(_tab->getId());
    adjustTabScrollOnTabSelection(*_tab);
    //renderTabToPixmap(_tab->getId());
    //layoutVisibleTabsOnly();
    //update();
    animateTab(*_tab, 0, _tab->getRect().width(),
               &TabBarWidget::onAnimationFinish, AnimConsts::AnimationStepHigh);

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

    for (int i=0;i<tab->getComponents().size();++i){
        auto component=tab->getComponents()[i];

        if(component->getComponentType()==component_type){
            return component;
        }
    }
    return nullptr;
}





void TabBarWidget::setTabComponent(TabId id,Component *compo,ComponentSide side){
    auto tab=getTabById(id);


    int left_last_index=0;
    auto &components=tab->getComponents();
    for (Component* component:components){
        
        if (component->getComponentSide()==ComponentSide::Right){
            break;
        }

        ++left_last_index;
    }

    components.insert(components.begin()+left_last_index,compo);

    compo->setComponentSide(side);

}


const TabBarStyle& TabBarWidget::getTabBarStyle(){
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
    tab->getTitleText()->setText(title);
    updateVisibleTabSizes();
    //layoutTabs(tab->getIndex());
    layoutVisibleTabsOnly();
    update();

}



void TabBarWidget::setTabIcon(TabId id,const QIcon& icon){

    auto tab=getTabById(id);
    if (!tab->getTabIcon()){return;}
    
    tab->getTabIcon()->setIcon(icon);
    updateTabSize(*tab);
    renderTabToPixmap(tab->getId());

    //layoutTabs(tab->getIndex());
    layoutVisibleTabsOnly();
    update();

}

void TabBarWidget::setTabRect(TabId id,const QRect& rect){
    auto tab=getTabById(id);
    tab->setRect(rect);
    updateTabSize(*tab);
    renderTabToPixmap(tab->getId());

    //layoutTabs(tab->getIndex());
    layoutVisibleTabsOnly();
    update();
    
}


TabId TabBarWidget::getSelectedTabId()const{
    if (!m_selectedTab){
        return InvalidTabId;
    }

    return m_selectedTab->getId();
}


TabId TabBarWidget::getHoveredTabId()const{
    if (!m_hoveredTab){
        return InvalidTabId;
    }

    return m_hoveredTab->getId();
}


int TabBarWidget::getIndexById(TabId id){
    return getTabById(id)->getIndex();
}

Tab* TabBarWidget::getTabByIndex(int index){
    if (index < 0 || index > static_cast<int>(m_tabs.size()))return nullptr;
    return m_tabs[index].get();
}

TabId TabBarWidget::getIdByIndex(int index)const{
    return m_tabs[index]->getId();
}

QFont TabBarWidget::getTabFont()const{
    return m_style.font;
}



QRect TabBarWidget::getTabRect(TabId id){
    return getTabById(id)->getRect();
}


int TabBarWidget::count()
{
    return static_cast<int>(m_tabs.size());
}


QIcon TabBarWidget::getTabIcon(TabId id)
{
    auto tab = getTabById(id);

    if (!tab || !tab->getTabIcon()) {
        return QIcon();
    }

    return tab->getTabIcon()->getIcon();
}

QString TabBarWidget::getTabTitle(TabId id){
    return getTabById(id)->getTitleText()->getText();
}


CustomButton* TabBarWidget::getCloseButton(){
    return m_closeButton;
}

ComponentType TabBarWidget::getCloseButtonType()    const{return m_CloseButtonType;}
ComponentType TabBarWidget::getTitleTextType()      const{return m_TitleTextType;}
ComponentType TabBarWidget::getTabIconButtonType()  const{return m_TabIconType;}

Tab* TabBarWidget::getTabById(TabId id){
    if(!isValidTabId(id))return nullptr;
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

    tab->setData(data);
}


const QVariant& TabBarWidget::getTabData(TabId id)
{
    auto &tab = m_tabs_hash[id];

    return tab->getData();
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
    
    if (tabPtr->isSelected()){
        return;
    }

    int current_w=tabPtr->getRect().width();
    
    if (tabPtr->isHovered()){
        clearHoveredTab();
    }

    clearSelectedTab();
    
    tabPtr->setSelected(true);
    m_selectedTab=tabPtr;
    //updateComponentShowOrHideState(id);
    
    if(update_paint){
        adjustTabScrollOnTabSelection(*m_selectedTab);
        //updateVisibleTabSizes();
        stopAnimateIfTabAnimating(*m_selectedTab);
        
        m_selectedTab->setSelected(true);
        updateComponentShowOrHideState(m_selectedTab->getId());
        updateTabSize(*m_selectedTab);
        int target_w=m_selectedTab->getRect().width();
        
        //updateComponentShowOrHideState(m_selectedtab->getId());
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
    
    m_selectedTab->setSelected(true);
    updateComponentShowOrHideState(m_selectedTab->getId());
    updateTabSize(*m_selectedTab);
    int current_w=m_selectedTab->getRect().width();
    
    m_selectedTab->setSelected(false);
    updateComponentShowOrHideState(m_selectedTab->getId());
    updateTabSize(*m_selectedTab);
    int target_w=m_selectedTab->getRect().width();

    adjustVisibleLayoutOnTabSizeChange(m_selectedTab->getIndex(),
                                       current_w - target_w);

    if ((m_selectedTab->getIndex() >= m_firtsVisibleTabIndex) &&
        (m_selectedTab->getIndex() <= m_lastVisibleTabIndex)) {
      animateTab(*m_selectedTab, current_w, target_w,
                &TabBarWidget::onAnimationFinish);
    }
    else{
        updateComponentShowOrHideState(m_selectedTab->getId());
        updateTabSize(*m_selectedTab);
        renderTabToPixmap(m_selectedTab->getId());
        update();
    }

    //updateComponentShowOrHideState(m_selectedtab->getId());
    //int old_width=m_selectedTab->rect.width();
    //updateTabSize(*m_selectedTab);
    //int new_width=m_selectedTab->rect.width();

    //renderTabToPixmap(m_selectedtab->getId());
    //layoutVisibleTabsOnly();
    //update();

    m_selectedTab=nullptr;
}


void TabBarWidget::setTabHoveredAndNotify(TabId id,bool update_paint){
    setTabHovered(id,update_paint);
    Tab* tabPtr=getTabById(id);

    if (!tabPtr->isSelected()){
        emit whenTabHovered(tabPtr->getId(),this);
    }
}


/**
 * @details Implementation notes:
 * - Same width-measuring technique as setTabSelected(): measure with hovered = true, measure
 *   with hovered = false, then set hovered = true again and animate from the old to the new width.
 */
void TabBarWidget::setTabHovered(TabId id,bool update_paint){
    
    Tab* tabPtr=getTabById(id);
    
    if (tabPtr->isHovered()){
        return;
    }
    
    clearHoveredTab();
    
    if (tabPtr->isSelected()){
        return;
    }
    
    tabPtr->setHovered(true);
    m_hoveredTab=tabPtr;
    updateComponentShowOrHideState(id);
    QApplication::setOverrideCursor(Qt::PointingHandCursor);
    
    if(update_paint){
        //updateTabSize(*tabPtr);
        //renderTabToPixmap(id);

        
        if(m_hoveredTab->isAnimating()){
            
            m_hoveredTab->setAnimating(false);
            m_hoveredTab->getAnimator()->stop();
            m_hoveredTab->clearAnimator();
            
        }
        
        int current_w=m_hoveredTab->getRect().width();
        m_hoveredTab->setHovered(true);
        updateComponentShowOrHideState(m_hoveredTab->getId());
        updateTabSize(*m_hoveredTab);
        int target_w=m_hoveredTab->getRect().width();

        m_hoveredTab->setHovered(false);
        updateComponentShowOrHideState(m_hoveredTab->getId());
        updateTabSize(*m_hoveredTab);

        m_hoveredTab->setHovered(true);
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
        //updateComponentShowOrHideState(m_hoveredtab->getId());
        //updateTabSize(*m_hoveredTab);
        //update(m_hoveredTab->rect)
        // ;

        if(m_hoveredTab->isAnimating()){
            
            m_hoveredTab->setAnimating(false);
            m_hoveredTab->getAnimator()->stop();
            m_hoveredTab->clearAnimator();
            
        }

        m_hoveredTab->setHovered(true);
        updateComponentShowOrHideState(m_hoveredTab->getId());
        updateTabSize(*m_hoveredTab);
        int current_w=m_hoveredTab->getRect().width();
        
        m_hoveredTab->setHovered(false);
        updateComponentShowOrHideState(m_hoveredTab->getId());
        updateTabSize(*m_hoveredTab);
        int target_w=m_hoveredTab->getRect().width();


        animateTab(*m_hoveredTab,current_w,target_w,&TabBarWidget::onAnimationFinish);

        //renderTabToPixmap(m_hoveredtab->getId());
        //layoutVisibleTabsOnly();
        //update();
        emit whenTabHovereLeave(m_hoveredTab->getId(),this);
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
    renderTabToPixmap(tab->getId());
    //layoutTabs(tab->getIndex());
    //layoutVisibleTabsOnly();
    update(tab->getRect());
}


void TabBarWidget::onCloseButtonHoverLeaved(TabId tabId,Component* component){
    CustomButton* button=qobject_cast<CustomButton*>(component);
    emit whenCloseButtonMouseLeave(tabId, button);

    auto &tab=m_tabs_hash[tabId];
    updateTabSize(*tab);
    renderTabToPixmap(tab->getId());
    //layoutTabs(tab->getIndex());
    //layoutVisibleTabsOnly();
    update(tab->getRect());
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
    auto rect=tab->getRect();
    rect.setWidth(val.currentValue);
    tab->setRect(rect);
    renderTabToPixmap(tab->getId());
    layoutVisibleTabsOnly();
    update();
}

void TabBarWidget::stopAnimateIfTabAnimating(Tab& tab){

    if(!tab.isAnimating())return;
    tab.setAnimating(false);
    tab.getAnimator()->stop();
    tab.clearAnimator();
}


void TabBarWidget::onAnimationFinish(AnimationValues& val,TabAnimator* animator){
    auto tab=animator->getTarget<Tab>();
    tab->setAnimating(false);
    tab->clearAnimator();                
    
    updateComponentShowOrHideState(tab->getId());
    updateTabSize(*tab);
    renderTabToPixmap(tab->getId());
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

    if (tab.isAnimating()) {
        return;
    }

    tab.initAnimator();
    AnimationValues anival;

    if (initial_w == target_w) {
        updateComponentShowOrHideState(tab.getId());
        updateTabSize(tab);
        renderTabToPixmap(tab.getId());
        layoutVisibleTabsOnly();
        update();
        return;
    }

    // anival.currentOpacity=anma;
    anival.initialValue = initial_w;
    anival.targetValue = target_w;
    anival.currentValue = initial_w;
    anival.step = step;

    connect(tab.getAnimator(), &TabAnimator::animationStep, this,
            &TabBarWidget::onAnimationSteps);

    connect(tab.getAnimator(), &TabAnimator::whenAnimationFinish, this,
            onFinishSlot);


    tab.setAnimating(true);
    tab.getAnimator()->startAnimate(anival);
}


void TabBarWidget::animateTab(
    Tab &tab, int initial_w, int target_w,
    std::function<void(AnimationValues&,TabAnimator*)>onFinishSlot,
    int step) {

    if (tab.isAnimating()) {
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

    connect(tab.getAnimator(), &TabAnimator::animationStep, this,
            &TabBarWidget::onAnimationSteps);

    connect(tab.getAnimator(), &TabAnimator::whenAnimationFinish, this,
            onFinishSlot);

    tab.setAnimating(true);
    tab.getAnimator()->startAnimate(anival);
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

    for (int i=0;i<tab->getComponents().size();++i){
        auto component=tab->getComponents()[i];

        if ((tab->isSelected() || tab->isHovered()) && (component->getVisibility()==Visibility::HoverAndActivated)){        
            component->show();
            visible_components.append(component);
        }

        else if (tab->isSelected() && (component->getVisibility()==Visibility::Activated)){
            component->show();
            visible_components.append(component);

        }
        
        else if (tab->isHovered() && (component->getVisibility()==Visibility::Hover)){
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

        if ((tab->isSelected() || tab->isHovered()) && (component->getVisibility()==Visibility::HoverAndActivated)){        
            component->show();
            visible_components.append(component);
        }

        else if (tab->isSelected() && (component->getVisibility()==Visibility::Activated)){
            component->show();
            visible_components.append(component);

        }
        
        else if (tab->isHovered() && (component->getVisibility()==Visibility::Hover)){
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
    QRect temp_rect=tab.getRect();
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
    for (auto component : tab.getComponents())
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
    if(tab.isSelected() || tab.isHovered()){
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
    tab.setRect(QRect(temp_rect.x(), 0, width, height()));
    
    if(tab.isSelected() || tab.isHovered()){
       //layoutTabs(tab.index);
       layoutVisibleTabsOnly();
   }
}

void TabBarWidget::updateTabSize(TabId id){
    auto tab=getTabById(id);
    if(!tab)return;
    updateTabSize(*tab);
}

void TabBarWidget::updateTab(TabId id){
    auto tab=getTabById(id);
    if(!tab)return;
    updateTab(*tab);
}

void TabBarWidget::updateTab(Tab& tab){
    updateComponentShowOrHideState(tab.getId());
    int currentWitdh= tab.getRect().width();
    updateTabSize(tab);
    int targetWitdh = tab.getRect().width();
    animateTab(tab, currentWitdh, targetWitdh, &TabBarWidget::onAnimationFinish);

}



void TabBarWidget::updateTabBar(){

    if(m_firtsVisibleTabIndex < 0)return;
    
    for (int i=m_firtsVisibleTabIndex; i<=m_lastVisibleTabIndex ; ++i ){

        auto tab = m_tabs[i].get();

        updateComponentShowOrHideState(tab->getId());

        int currentWitdh= tab->getRect().width();
        updateTabSize(*tab);
        int targetWitdh = tab->getRect().width();

        animateTab(*tab, currentWitdh, targetWitdh, &TabBarWidget::onAnimationFinish);

    }

}
 

void TabBarWidget::updateTabIndexes(int from){

    for(int i=from;i<m_tabs.size();++i){
        m_tabs[i]->setIndex(i);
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
    int index=tabPtr->getIndex();

    int tabWidth=tabPtr->getRect().width();
    
    if(tabPtr->isSelected()){
        tabPtr->setSelected(false);
        m_selectedTab=nullptr;}
    if(tabPtr->isHovered()){
        tabPtr->setHovered(false);
        m_hoveredTab=nullptr;}

    updateComponentShowOrHideState(tabPtr->getId());
    tabPtr->setMouseTracking(false);
    animateTab(*tabPtr, tabWidth, 0, 
        &TabBarWidget::onRemoveAnimationFinish,
               AnimConsts::AnimationStepHigh);
}

void TabBarWidget::onRemoveAnimationFinish(AnimationValues& val,TabAnimator* animator){
    auto tab=animator->getTarget<Tab>();
    removeTabPermenent(*tab,val.initialValue);
}


void TabBarWidget::removeTabPermenent(Tab& tab,int tabWidth){
    
    TabId id=tab.getId();
    int index=tab.getIndex();
    m_tabs.erase(m_tabs.begin() + index);   
    m_tabs_hash.remove(id);

    updateTabIndexes();
    
    tabWidth+=m_style.metrics.tabSpacing;
    adjustVisibleLayoutOnTabSizeChange(tab.getIndex(),tabWidth);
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
    auto rect=tab->getRect();
    rect.moveLeft(tab->getRect().x() - width_diff);
    tab->setRect(rect);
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
    QRect fvtRect=firstVisibleTab->getRect();
    
    fvtRect.setX(firstVisibleTab->getRect().x() + m_scrollValue);
    fvtRect.setRight(firstVisibleTab->getRect().right() + m_scrollValue); 
    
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
            auto rect=prevTab->getRect();
            rect.moveLeft(
                (firstVisibleTab->getRect().x() - prevTab->getRect().width())
                - m_style.metrics.tabSpacing
            );
            prevTab->setRect(rect);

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

    if ((m_tabs[m_lastVisibleTabIndex]->getRect().right() + m_style.metrics.tabSpacing) < m_viewPortRight){
        if (m_scrollValue <= 1){
            m_indicatorColor=m_style.colors.outOfViewPortIndicatore;
            m_scrollValue=0;
        }
    }


    // Not scrolled: the first tab always starts at the viewport's left edge.
    if ((m_firtsVisibleTabIndex == 0) && (m_scrollOffset == 0)){
        auto rect=m_tabs[0]->getRect();
        rect.moveLeft(ViewPortLeft);
        m_tabs[0]->setRect(rect);
        
        m_scrollValue = 0;
    }

    x=m_tabs[m_firtsVisibleTabIndex]->getRect().x() + m_scrollValue;
    x-=m_style.metrics.tabSpacing;
    for(int i=m_firtsVisibleTabIndex;i <= (total_tabs-1);++i){

        auto& tab=m_tabs[i];
        
        x+=m_style.metrics.tabSpacing;
        tab->setRect(QRect(x, 0, tab->getRect().width() ,this->height()));

        m_lastVisibleTabIndex=i;
        tab->setIndex(i);

        if((tab->getRect().x() < m_viewPortRight) && (m_viewPortRight <= (tab->getRect().right()+m_style.metrics.tabSpacing))){
            m_needScrolling=true;   
            break;
        }

        x+=tab->getRect().width();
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
    auto tab_rect=target_tab.getRect();
    
    if (target_tab.getIndex() <= m_firtsVisibleTabIndex){

        tab_rect.moveLeft(ViewPortLeft);
        m_firtsVisibleTabIndex=target_tab.getIndex();
    }

    else if(target_tab.getIndex() >= m_lastVisibleTabIndex){
        //m_lastVisibleTabIndex=0;
        tab_rect.moveLeft(ViewPortLeft);

        for (int i=m_lastVisibleTabIndex;i<=target_tab.getIndex();++i){
            
            scrollTabs(DirectionRight);

            if((target_tab.getRect().x()==ViewPortLeft) || (target_tab.getRect().right()>m_viewPortRight)){
                i=0;
            }
            else {
                i=m_lastVisibleTabIndex;        
            }
        }   

    }

    target_tab.setRect(tab_rect);

}

void TabBarWidget::jumpOnFirstTab(){
    if(m_tabs.empty())return;
    adjustTabScrollOnTabSelection(*getTabByIndex(0));
}


void TabBarWidget::jumpOnLastTab(){
    if(m_tabs.empty())return;
    if(m_lastVisibleTabIndex > m_firtsVisibleTabIndex)
    adjustTabScrollOnTabSelection(*getTabByIndex((count()-1)));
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
        processComponentLeave(m_hoveredTab->getId());
        clearHoveredTab();
    }

    if(m_selectedTab){
        processComponentLeave(m_selectedTab->getId());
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
    auto back_rect=tab->getRect();
    
    // Pixmap-local coordinates: the tab must be drawn at x = 0 here (NOT ViewPortLeft).
    auto tab_rect=tab->getRect();

    tab_rect.moveLeft(0);
    tab->setRect(tab_rect);

    QPixmap pix(tab->getRect().size());
    pix.fill(Qt::transparent);

    QPainter painter(&pix);
    // Convert widget coordinates into pixmap-local coordinates.
    //painter.translate(-tab->rect.topLeft());

    paintTab(painter, *tab);

    tab->setRect(back_rect);
    tab->setTabPixMap(pix);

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
            p.drawPixmap(tab.getRect().topLeft(),tab.getTabPixMap());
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
    
    QRect rect=tab.getRect();

    if(tab.isHovered())
    {           
        p.fillRect(rect,m_style.colors.hover);
        paintTabComponents(p, tab, Visibility::Hover);
        paintTabBorder(p, rect, m_style.colors.hoverBorder);
    }

    else if(tab.isSelected()){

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


    QRect rect=tab.getRect();
    
    int x=rect.x();
    int end_x=rect.right();
    int y=0;

    for (int i=0; i < tab.getComponents().size();i++){
        Component* components=tab.getComponents()[i];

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
        x=tab->getRect().x();
        width=tab->getRect().width();
        
        end_x = x + width;

        if (x <= mouseX && end_x >= mouseX) {
            return tab->getId();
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
    const QRect &rect=tab->getRect();
    
    if (tab->isAnimating()){
        return nullptr;}
        
    if (!tab->isSelected() && !tab->isHovered()){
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
        
    for (int i=0; i < tab->getComponents().size();++i){
        Component* component=tab->getComponents()[i];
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
        if (!tab->hasMouseTracking())return;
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
        
        //stopAnimateIfTabAnimating(*m_tabs[m_selectedTab->getIndex()]);
        animateTab(*m_selectedTab,m_selectedTab->getRect().width(),0,
        [this](AnimationValues& val,TabAnimator* animator){
            auto tab=animator->getTarget<Tab>();
            m_movingTab = std::move(m_tabs[tab->getIndex()]);
            
            m_tabs.erase(m_tabs.begin()+m_movingTab->getIndex());
            m_tabs_hash.remove(m_movingTab->getId());
            m_selectedTab=nullptr;
            m_movingTab->setSelected(false);
            
            tab->setAnimating(false);
            tab->clearAnimator();  

            processTabMove();
            updateTabIndexes(m_movingTab->getIndex());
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

        m_autoTabScrollTimer->start(TimerInterval30FPS);
        return;
    }   
    
    else if ((m_mousePos.x() >= (m_viewPortRight - AutoScrollEdgeWidth))
        && (m_mousePos.x() <= m_viewPortRight)
        ){
        m_direction=DirectionRight;

        m_tabPlaceIndicatorRect.moveLeft(m_viewPortRight - m_style.metrics.tabSpacing);
        m_indicatorColor=m_style.colors.autoScrollEdgeIndicatore;
    
        m_autoTabScrollTimer->start(TimerInterval30FPS);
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
    QRect rect=tab->getRect();


    int middleX=(rect.x()+rect.right())/2;
    
    QRect indicatore_rect=rect;
    

    if (middleX > m_mousePos.x()){
        indicatore_rect.setX(rect.x()-m_style.metrics.tabSpacing);    
        m_movingTabPlaceIndex=tab->getIndex();
    
    }
    else {
        indicatore_rect.setX(rect.right()+1);    
        m_movingTabPlaceIndex=tab->getIndex()+1;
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

        int id=m_movingTab->getId();
        
        m_tabs.insert(m_tabs.begin() + m_movingTabPlaceIndex,std::move(m_movingTab));
        m_movingTab=nullptr;

        m_tabs_hash[id] = &* m_tabs[m_movingTabPlaceIndex];     


        if(m_movingTabPlaceIndex==0){
            auto rect=m_tabs[m_movingTabPlaceIndex]->getRect();
            rect.moveLeft(ViewPortLeft);
            m_tabs[m_movingTabPlaceIndex]->setRect(rect);
        }
        //setTabSelectedAndNotify(id,false);

        setTabSelected(id,false);
        updateComponentShowOrHideState(id);
        m_tabPlaceIndicatorRect=QRect();
        updateTabSize(* m_tabs[m_movingTabPlaceIndex]);
        //updateTabIndexes();
        
        animateTab(*m_tabs[m_movingTabPlaceIndex],0,m_tabs[m_movingTabPlaceIndex]->getRect().width(),
        [this](AnimationValues& val,TabAnimator* animator){
            auto tab= animator->getTarget<Tab>();
            tab->setAnimating(false);
            tab->clearAnimator();  
            
            renderTabToPixmap( tab->getId());

            m_movingTabPlaceIndex=-1;
        },AnimConsts::AnimationStepHigh);
    }
    //defult place
    else {
        m_movingTabPlaceIndex=m_movingTab->getIndex();
        int id=m_movingTab->getId();
        m_tabs.insert(m_tabs.begin() + m_movingTabPlaceIndex,std::move(m_movingTab));

        m_tabs_hash[id] = &* m_tabs[m_movingTabPlaceIndex];        


        setTabSelected(id,false);
        updateComponentShowOrHideState(id);

        m_tabPlaceIndicatorRect=QRect();
        updateTabSize(* m_tabs[m_movingTabPlaceIndex]);
        //updateTabIndexes();
        
        animateTab(*m_tabs[m_movingTabPlaceIndex],0,m_tabs[m_movingTabPlaceIndex]->getRect().width(),
        [this](AnimationValues& val,TabAnimator* animator){
            auto tab=animator->getTarget<Tab>();
            tab->setAnimating(false);
            tab->clearAnimator();  
            
            renderTabToPixmap( tab->getId());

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
 
    m_scrollAmount=m_autoScrollAmount;
    if (m_direction == DirectionLeft){
        scrollTabs(DirectionLeft);
    }
    
    if (m_direction==DirectionRight){
        scrollTabs(DirectionRight);
    }

    if(m_direction==DirectionNone){
        m_autoTabScrollTimer->stop();
    }
    //reset for wheel scroll 
    m_scrollAmount=ScrollAmount;

}



/**
 * @brief Scrolls the tab strip by one step in the given direction.
 * @details Implementation notes:
 * - m_scrollOffset is clamped at 0; m_scrollValue = old offset - new offset is the signed delta
 *   consumed by layoutVisibleTabsOnly(), then reset to 0.
 */
void TabBarWidget::scrollTabs(int direction,bool _update)
{
    const int oldScrollOffset = m_scrollOffset;

    m_scrollOffset += direction * m_scrollAmount;
    m_scrollOffset = qMax(0, m_scrollOffset);

    m_scrollValue = oldScrollOffset - m_scrollOffset;

    if (m_hoveredTab) {
        clearHoveredTab();
    }
    if(_update){
        layoutVisibleTabsOnly();
        m_scrollValue = 0;

        update();
    } 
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

    if(event->button() == Qt::LeftButton){
        m_autoScrollAmount=2;        
    }
    else if (event->button() == Qt::RightButton) {
        m_autoScrollAmount=12;    
    }
    
    if (m_leftScrollBtn.isMouseOver()){
        m_leftScrollBtn.setPressed(true);
        m_direction=DirectionLeft;
        m_autoTabScrollTimer->start(TimerInterval60FPS);
        return;
    }

    if (m_rightScrollBtn.isMouseOver()){
        m_rightScrollBtn.setPressed(true);
        m_direction=DirectionRight;
        m_autoTabScrollTimer->start(TimerInterval60FPS);
        return;
    }

    int id = tabHitTest(event->pos().x());
    
    if (! isValidTabId(id))return;

    Component* component=tabComponentsHitTest(m_mousePos,id);
    if (component){
        //component->whenPressed(id,component);

        component->flipToggleState();
        onComponentPressed(id, component);
        updateTab(id);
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

void ScrollButton::initAnimator(){
    m_animator=std::make_unique<TabAnimator>();
    getAnimator()->setTargetObj<ScrollButton>(this);
}
