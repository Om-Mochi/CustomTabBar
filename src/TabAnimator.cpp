#include "TabBar/TabAnimator.h"
#include <qdebug.h>
#include <qobject.h>
#include <qtimer.h>



TabAnimator::TabAnimator():QObject(nullptr){

    m_animTabTimer=new QTimer(this);
    
    connect(m_animTabTimer, &QTimer::timeout,
        this, &TabAnimator::processTabAnimation);

}

TabAnimator::~TabAnimator(){
    emit whenDestroyed(m_animVal,this);    
    m_animTabTimer->stop();
}


void TabAnimator::startAnimate(AnimationValues& val){
    m_animVal=val;
    m_animTabTimer->start(AnimConsts::AnimationTimerInterval60F);
    
}

void TabAnimator::stop(){
    m_animTabTimer->stop();
}

/**
 * @details Implementation notes:
 * - Direction is chosen on every tick: if currentValue <= targetValue it grows, otherwise it shrinks.
 * - The step is clamped so the value never overshoots; reaching the target sets the @c finish flag.
 * - animationStep() is always emitted first (also on the final tick), then, if finished, the
 *   timer is stopped and whenAnimationFinish() is emitted. The slot may destroy this animator.
 */
void TabAnimator::processTabAnimation(){
    
    if(m_animVal.currentValue <= m_animVal.targetValue){

        m_animVal.currentValue += m_animVal.step;
        
        if(m_animVal.currentValue >= m_animVal.targetValue){
            m_animVal.currentValue=m_animVal.targetValue;
            finish=true;
        }
        
    }

    else if(m_animVal.currentValue >= m_animVal.targetValue){

        m_animVal.currentValue -= m_animVal.step;
        
        if(m_animVal.currentValue <= m_animVal.targetValue){
            m_animVal.currentValue=m_animVal.targetValue;
            finish=true;
        
        }
        
    }
    

    emit animationStep(m_animVal,this);

    if (finish){
        m_animTabTimer->stop();
        emit whenAnimationFinish(m_animVal,this);
    }
}