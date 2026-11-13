#include <QApplication>
#include <QFileIconProvider>
#include <QFileInfo>
#include <QHash>
#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <qdebug.h>
#include <qglobal.h>
#include <qobject.h>

#include "ComponentInterface.h"
#include "CustomButton.h"
#include "TabBar/TabBarWidget.h"

static QIcon nativeFileIcon(const QString &fileName)
{
    static QFileIconProvider provider;
    return provider.icon(QFileInfo(QStringLiteral("file.") + QFileInfo(fileName).suffix()));
}

static CustomButton *makeButton(const QIcon &icon, ComponentType type,
                                Visibility visibility = Visibility::Manual)
{
    auto *button = new CustomButton();
    button->setIcon(icon);
    button->setSize(QSize(18, 18));
    button->setVisibility(visibility);
    button->setComponentType(type);
    button->setClickable(true);
    button->hide();
    return button;
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QMainWindow window;
    window.setWindowTitle(QStringLiteral("TabBar component demo"));
    window.resize(980, 580);

    auto *central = new QWidget(&window);
    auto *layout = new QVBoxLayout(central);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(10);

    auto *controls = new QHBoxLayout();
    auto *addButton = new QPushButton(QStringLiteral("Add tab"));
    auto *removeButton = new QPushButton(QStringLiteral("Close selected tab"));
    auto *lockButton = new QPushButton(QStringLiteral("Lock selected tab"));
    auto *maximizeButton = new QPushButton(QStringLiteral("Show maximize control"));
    auto *insertTabAtbtn = new QPushButton(QStringLiteral("add tab at 4"));
    auto *add100_btn = new QPushButton(QStringLiteral("add 10000 tabs"));

    controls->addWidget(addButton);
    controls->addWidget(removeButton);
    controls->addWidget(lockButton);
    controls->addWidget(maximizeButton);
    controls->addWidget(insertTabAtbtn);
    controls->addWidget(add100_btn);

    controls->addStretch();
    layout->addLayout(controls);

    auto *tabBar = new TabBarWidget();
    tabBar->setTabCloseble(true);
    tabBar->setCloseButtonIcon(QIcon(QStringLiteral(":/icons/close_icon.png")));
    layout->addWidget(tabBar);

    auto *pages = new QStackedWidget();
    pages->setStyleSheet(QStringLiteral("QStackedWidget { border: 1px solid #46515c; background: #20252b; }"));
    layout->addWidget(pages, 1);
    window.setCentralWidget(central);

    // ComponentType values are unique identifiers used to retrieve each
    // per-tab component later. They are deliberately not enum values.
    const ComponentType LockComponentType = TabBarWidget::initComponentType();
    const ComponentType MaximizeComponentType = TabBarWidget::initComponentType();
    QHash<TabId, QWidget *> tabPages;
    QHash<TabId, bool> minimized_list;
    QHash<TabId, bool> maximized_list;

    const QStringList examples = {"main.cpp", "app.js", "data.sql", "image.png", "build.cmake", "notes.md"};
    int nextExample = 0;

    auto addTab = [&](const QString &fileName) {

        auto tab = tabBar->createTab(fileName, nativeFileIcon(fileName));
        auto id=tab->getId();
        tabBar->addTab(std::move(tab));
        
        auto *page = new QLabel(QStringLiteral("Content page for %1").arg(fileName));
        
        page->setAlignment(Qt::AlignCenter);
        page->setStyleSheet(QStringLiteral("color: #e5e7eb; font-size: 20px;"));
        pages->addWidget(page);
        tabPages.insert(id, page);

        minimized_list.insert(id, false);
        maximized_list.insert(id, false);


        auto *lockCompo = new CustomButton();
        lockCompo->setIcon(QIcon(QStringLiteral(":/icons/lock.png")));
        lockCompo->setSize(QSize(18, 18));
        lockCompo->setVisibility(Visibility::Manual);
        lockCompo->setComponentType(LockComponentType);
        lockCompo->setClickable(true);
        
        auto *maximizeCompo = new CustomButton();
        maximizeCompo->setIcon(QIcon(QStringLiteral(":/icons/maximize.png")));
        maximizeCompo->setSize(QSize(18, 18));
        maximizeCompo->setVisibility(Visibility::Manual);
        maximizeCompo->setComponentType(MaximizeComponentType);
        maximizeCompo->setClickable(true);
        
        tabBar->setTabComponent(id, lockCompo,ComponentSide::Left);
        tabBar->setTabComponent(id, maximizeCompo,ComponentSide::Left);
        tabBar->setTabSelected(id);
        //tabBar->updateTabPaint(id);
    };

    QObject::connect(addButton, &QPushButton::clicked, [&] {
        addTab(examples.at(nextExample++ % examples.size()));
    });

    auto removeTab = [&](TabId id) {
        if (id == InvalidTabId)
            return;
        tabBar->removeTab(id);
        if (QWidget *page = tabPages.take(id)) {
            pages->removeWidget(page);
            delete page;
        }
        minimized_list.remove(id);
        maximized_list.remove(id);
    };


    QObject::connect(add100_btn, &QPushButton::clicked, [&] {
        
        for (int i=0;i <=10000 ; ++i){
            addTab(examples.at(nextExample++ % examples.size()));
        }

    });

    QObject::connect(removeButton, &QPushButton::clicked, [&] {
        removeTab(tabBar->getSelectedTabId());
    });
    QObject::connect(insertTabAtbtn, &QPushButton::clicked, [&] {
        auto fileName="main.cpp";
        auto tab = tabBar->createTab(fileName, nativeFileIcon(fileName));
        auto id=tab->getId();
        tabBar->insertTab(std::move(tab),5);
        
        auto *page = new QLabel(QStringLiteral("Content page for %1").arg(fileName));
        
        page->setAlignment(Qt::AlignCenter);
        page->setStyleSheet(QStringLiteral("color: #e5e7eb; font-size: 20px;"));
        pages->addWidget(page);
        tabPages.insert(id, page);

        minimized_list.insert(id, false);
        maximized_list.insert(id, false);


        auto *lockCompo = new CustomButton();
        lockCompo->setIcon(QIcon(QStringLiteral(":/icons/lock.png")));
        lockCompo->setSize(QSize(18, 18));
        lockCompo->setVisibility(Visibility::Manual);
        lockCompo->setComponentType(LockComponentType);
        lockCompo->setClickable(true);
        
        auto *maximizeCompo = new CustomButton();
        maximizeCompo->setIcon(QIcon(QStringLiteral(":/icons/maximize.png")));
        maximizeCompo->setSize(QSize(18, 18));
        maximizeCompo->setVisibility(Visibility::Manual);
        maximizeCompo->setComponentType(MaximizeComponentType);
        maximizeCompo->setClickable(true);
        
        tabBar->setTabComponent(id, lockCompo,ComponentSide::Left);
        tabBar->setTabComponent(id, maximizeCompo,ComponentSide::Left);

    });

    QObject::connect(lockButton, &QPushButton::clicked, [&] {
        const TabId id = tabBar->getSelectedTabId();
        if (id == InvalidTabId)
            return;
        if (auto *lock = tabBar->getTabComponentByComponentType(id, LockComponentType)) {
            if (auto *button = qobject_cast<CustomButton *>(lock))
                button->setIcon(QIcon(QStringLiteral(":/icons/lock.png")));
            lock->show();
            tabBar->updateTab(id);
        }
    });
    QObject::connect(maximizeButton, &QPushButton::clicked, [&] {
        const TabId id = tabBar->getSelectedTabId();
        if (id == InvalidTabId)
            return;
        if (auto *maximize = tabBar->getTabComponentByComponentType(id, MaximizeComponentType)) {
            maximize->show();
            tabBar->updateTab(id);
        }
    });
    QObject::connect(tabBar, &TabBarWidget::whenCloseButtonPressed, [&](TabId id, CustomButton *) {
        if (tabPages.contains(id)) {
            QWidget *page = tabPages.take(id);
            pages->removeWidget(page);
            delete page;
            minimized_list.remove(id);
            maximized_list.remove(id);
        }
    });

    QObject::connect(tabBar, &TabBarWidget::whenTabSelected, [&](TabId id, TabBarWidget *) {
        if (tabPages.contains(id))
            pages->setCurrentWidget(tabPages.value(id));
    });

    QObject::connect(tabBar, &TabBarWidget::whenComponentPressed,
                     [&](TabBarWidget *tb, TabId id, Component *component) {
        
        if (!tb->isValidTabId(id))
            return;

        if (component->getComponentType() == LockComponentType) {
            // Pressing the visible lock control dismisses its icon for this tab.
            component->hide();

        } else if (component->getComponentType() == MaximizeComponentType) {
            auto *button = qobject_cast<CustomButton *>(component);
            const bool nowMaximized = !maximized_list.value(id, false);
            maximized_list[id] = nowMaximized;
            minimized_list[id] = false;
            button->setIcon(QIcon(nowMaximized ? QStringLiteral(":/icons/unmaximize.png")
                                               : QStringLiteral(":/icons/maximize.png")));
            pages->setVisible(!minimized_list.value(id, false));
        }
        tb->updateTab(id);
    });

    QObject::connect(tabBar, &TabBarWidget::whenComponentMouseEnter,
                     [&](TabBarWidget *tb, TabId id, Component *component) {
                      
        if(component->getComponentType()==LockComponentType){
            auto lockBtn=qobject_cast<CustomButton*>(component);
            lockBtn->setIcon(QIcon(QStringLiteral(":/icons/unlock.png")));
        }

        if(component->getComponentType()==MaximizeComponentType){
            auto maxBtn=qobject_cast<CustomButton*>(component);
            maxBtn->setIcon(QIcon(QStringLiteral(":/icons/unmaximize.png")));
        }
    
        if(component->getComponentType()==tb->getCloseButtonType()){
            auto maxBtn=qobject_cast<CustomButton*>(component);
            maxBtn->setIcon(QIcon(QStringLiteral(":/icons/close_orange_icon.png")));
        }
        tb->updateTab(id);
    
    });


    QObject::connect(
        tabBar, &TabBarWidget::whenComponentMouseLeave,
        [&](TabBarWidget *tb, TabId id, Component *component) {
        


        if (component->getComponentType() == LockComponentType &&
              !component->isHidden()) {
            if (auto *button = qobject_cast<CustomButton *>(component))
              button->setIcon(QIcon(QStringLiteral(":/icons/lock.png")));
          }

          if (component->getComponentType() == MaximizeComponentType &&
              !component->isHidden()) {
            if (auto *button = qobject_cast<CustomButton *>(component))
              button->setIcon(QIcon(QStringLiteral(":/icons/maximize.png")));
          }

        if(component->getComponentType()==tb->getCloseButtonType()){
            auto maxBtn=qobject_cast<CustomButton*>(component);
            maxBtn->setIcon(QIcon(QStringLiteral(":/icons/close_icon.png")));
        }
        tb->updateTab(id);
    
        });

    QObject::connect(tabBar, &TabBarWidget::whenCloseButtonMouseEnter,
                     [&](TabId, CustomButton *) {
        tabBar->setCloseButtonIcon(QIcon(QStringLiteral(":/icons/close_orange_icon.png")));
    });
    QObject::connect(tabBar, &TabBarWidget::whenCloseButtonMouseLeave,
                     [&](TabId, CustomButton *) {
        tabBar->setCloseButtonIcon(QIcon(QStringLiteral(":/icons/close_icon.png")));
    });

    // Add one starting tab so the component controls are visible immediately.
    addTab(QStringLiteral("main.cpp"));
    window.show();
    return app.exec();
}
