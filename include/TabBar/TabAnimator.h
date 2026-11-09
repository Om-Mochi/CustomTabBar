/**
 * @file TabAnimator.h
 * @brief Small timer-driven animator that moves a tab's width toward a target value.
 * @details One TabAnimator is created per animation (see TabBarWidget::animateTab()). It
 * emits animationStep() on every timer tick and whenAnimationFinish() once the target is reached.
 */
#pragma once

#include <qobject.h>
#include <qtimer.h>
#include <qtmetamacros.h>


namespace AnimConsts {

    constexpr float MaxOpacity = 255;
    
    constexpr int AnimationTimerInterval60F = 16;
    constexpr int AnimationTimerInterval30F = 33;

    constexpr int OpacityStep = 15;
    constexpr int AnimationStepVeryLow = 1;
    constexpr int AnimationStepLow = 2;
    constexpr int AnimationStepMedium = AnimationStepLow * 2;
    constexpr int AnimationStepHigh = AnimationStepLow * 3;

}



/**
 * @brief Snapshot of an animation, passed to the animator and back through its signals.
 * @details Only tabIndex, currentValue and targetValue are used by the width animation; the
 * opacity fields are reserved for fading.
 */
struct AnimationValues
{    
    float currentOpacity = AnimConsts::MaxOpacity;
    float maxOpacity = AnimConsts::MaxOpacity;
    
    int targetValue = 0;
    int initialValue = 0;
    int currentValue = 0;
    int step = AnimConsts::AnimationStepLow;
    void reset()
    {
        *this = AnimationValues{};
    }
};


/**
 * @brief Animates an integer value (a tab width) from a start to a target value in fixed steps.
 * @details Every AnimConsts::AnimationTimerInterval milliseconds the value moves by
 * AnimConsts::AnimationStep pixels toward the target, so the duration depends on the distance.
 * Usage:
 * @code
 * AnimationValues v;
 * v.tabIndex = 2; v.currentValue = 80; v.targetValue = 140;
 * connect(&animator, &TabAnimator::animationStep, this, &MyClass::onStep);
 * connect(&animator, &TabAnimator::whenAnimationFinish, this, &MyClass::onDone);
 * animator.startAnimate(v);
 * @endcode
 */
class TabAnimator:public QObject{
    Q_OBJECT

    public:
    explicit TabAnimator();
    ~TabAnimator();
    QTimer* m_animTabTimer=nullptr;
    QTimer* m_animFadeOutTimer=nullptr;
    QTimer* m_animFadeInTimer=nullptr;
    

    /**
     * @brief Performs one animation tick (called by the timer).
     * @details Moves the value one step toward the target, emits animationStep(), and when the
     * target is reached stops the timer and emits whenAnimationFinish().
     */
    void processTabAnimation();     
    void stop();

    /**
     * @brief Starts the animation.
     * @param val Start values: currentValue is the start width, targetValue the end width, tabIndex identifies the tab.
     */
    void startAnimate(AnimationValues& val);
    

    template<typename T>
    void setTargetObj(T* object)
    {
        m_targetObject = static_cast<void*>(object);
    }
    template<typename T>
    T* getTarget(){
        return static_cast<T*>(m_targetObject);
    }
    
    private: 

    void*m_targetObject=nullptr;

    AnimationValues m_animVal;    
    bool finish=false;

    signals:
    void whenAnimationFinish(AnimationValues& val,TabAnimator* animator);
    void animationStep(AnimationValues& val,TabAnimator* animator);
    void whenDestroyed(AnimationValues& val,TabAnimator* animator);

};