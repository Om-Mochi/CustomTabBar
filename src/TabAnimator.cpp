#include "TabBar/TabAnimator.h"
#include <qdebug.h>
#include <qobject.h>
#include <qtimer.h>



TabAnimator::TabAnimator():QObject(nullptr){

    m_animTabTimer=new QTimer(this);
    
    connect(m_animTabTimer, &QTimer::timeout,
        this, &TabAnimator::processTabAnimation);

}

void TabAnimator::startAnimate(AnimationValues& val){
    m_animVal=val;
    m_animTabTimer->start(AnimConsts::AnimationTimerInterval);
    
}

void TabAnimator::stop(){
    m_animTabTimer->stop();
}
void TabAnimator::processTabAnimation(){
    
    if(m_animVal.currentValue <= m_animVal.targetValue){

        m_animVal.currentValue += AnimConsts::AnimationStep;
        
        if(m_animVal.currentValue >= m_animVal.targetValue){
            m_animVal.currentValue=m_animVal.targetValue;
            finish=true;
        }
        
    }

    else if(m_animVal.currentValue >= m_animVal.targetValue){

        m_animVal.currentValue -= AnimConsts::AnimationStep;
        
        if(m_animVal.currentValue <= m_animVal.targetValue){
            m_animVal.currentValue=m_animVal.targetValue;
            finish=true;
        
        }
        
    }
    

    emit animationStep(m_animVal);

    if (finish){
        m_animTabTimer->stop();
        emit whenAnimationFinish(m_animVal);
    }
}