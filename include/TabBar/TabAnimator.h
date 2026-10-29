#pragma once

#include <qobject.h>
#include <qtimer.h>
#include <qtmetamacros.h>


namespace AnimConsts {

    constexpr float MaxOpacity = 255;

    constexpr int AnimationTimerInterval = 16;

    constexpr int OpacityStep = 15;
    constexpr int AnimationStep = 2;


}



struct AnimationValues
{    
    int tabIndex=-1;
    float currentOpacity = AnimConsts::MaxOpacity;
    float maxOpacity = AnimConsts::MaxOpacity;
    
    int targetValue = 0;
    int currentValue = 0;
        
    void reset()
    {
        *this = AnimationValues{};
    }
};


class TabAnimator:public QObject{
    Q_OBJECT

    public:
    explicit TabAnimator();

    QTimer* m_animTabTimer=nullptr;
    QTimer* m_animFadeOutTimer=nullptr;
    QTimer* m_animFadeInTimer=nullptr;
    
    void processTabAnimation();     
    void stop();
    void startAnimate(AnimationValues& val);
    
    private: 
    AnimationValues m_animVal;
    bool finish=false;

    signals:
    void whenAnimationFinish(AnimationValues& val);
    void animationStep(AnimationValues& val);


};