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
    controls->addWidget(addButton);
    controls->addWidget(removeButton);
    controls->addWidget(lockButton);
    controls->addWidget(maximizeButton);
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
    const ComponentType lockComponentType = TabBarWidget::initComponentType();
    const ComponentType sizeComponentType = TabBarWidget::initComponentType();
    QHash<TabId, QWidget *> tabPages;
    QHash<TabId, bool> minimized;
    QHash<TabId, bool> maximized;

    const QStringList examples = {"main.cpp", "app.js", "data.sql", "image.png", "build.cmake", "notes.md"};
    int nextExample = 0;

    auto addTab = [&](const QString &fileName) {
        const TabId id = tabBar->addTab(fileName, nativeFileIcon(fileName));
        auto *page = new QLabel(QStringLiteral("Content page for %1").arg(fileName));
        page->setAlignment(Qt::AlignCenter);
        page->setStyleSheet(QStringLiteral("color: #e5e7eb; font-size: 20px;"));
        pages->addWidget(page);
        tabPages.insert(id, page);
        minimized.insert(id, false);
        maximized.insert(id, false);

        auto *lock = makeButton(QIcon(QStringLiteral(":/icons/lock.png")), lockComponentType,
                                Visibility::Manual);
        tabBar->setTabComponent(id, lock, ComponentSide::Left);

        auto *size = makeButton(QIcon(QStringLiteral(":/icons/maximize.png")), sizeComponentType,
                                Visibility::Manual);
        tabBar->setTabComponent(id, size, ComponentSide::Right);
        
        tabBar->setTabSelected(id);
        tabBar->updateTabPaint(id);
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
        minimized.remove(id);
        maximized.remove(id);
    };
    QObject::connect(removeButton, &QPushButton::clicked, [&] {
        removeTab(tabBar->getSelectedTabId());
    });
    QObject::connect(lockButton, &QPushButton::clicked, [&] {
        const TabId id = tabBar->getSelectedTabId();
        if (id == InvalidTabId)
            return;
        if (auto *lock = tabBar->getTabComponentByComponentType(id, lockComponentType)) {
            if (auto *button = qobject_cast<CustomButton *>(lock))
                button->setIcon(QIcon(QStringLiteral(":/icons/lock.png")));
            lock->show();
            tabBar->updateTabPaint(id);
        }
    });
    QObject::connect(maximizeButton, &QPushButton::clicked, [&] {
        const TabId id = tabBar->getSelectedTabId();
        if (id == InvalidTabId)
            return;
        if (auto *maximize = tabBar->getTabComponentByComponentType(id, sizeComponentType)) {
            maximize->show();
            tabBar->updateTabPaint(id);
        }
    });
    QObject::connect(tabBar, &TabBarWidget::whenCloseButtonPressed, [&](TabId id, CustomButton *) {
        if (tabPages.contains(id)) {
            QWidget *page = tabPages.take(id);
            pages->removeWidget(page);
            delete page;
            minimized.remove(id);
            maximized.remove(id);
        }
    });

    QObject::connect(tabBar, &TabBarWidget::whenTabSelected, [&](TabId id, TabBarWidget *) {
        if (tabPages.contains(id))
            pages->setCurrentWidget(tabPages.value(id));
    });

    QObject::connect(tabBar, &TabBarWidget::whenComponentPressed,
                     [&](TabBarWidget *, TabId id, Component *component) {
        if (!tabBar->isValidTabId(id))
            return;
        if (component->getComponentType() == lockComponentType) {
            // Pressing the visible lock control dismisses its icon for this tab.
            component->hide();
        } else if (component->getComponentType() == sizeComponentType) {
            auto *button = qobject_cast<CustomButton *>(component);
            const bool nowMaximized = !maximized.value(id, false);
            maximized[id] = nowMaximized;
            minimized[id] = false;
            button->setIcon(QIcon(nowMaximized ? QStringLiteral(":/icons/unmaximize.png")
                                               : QStringLiteral(":/icons/maximize.png")));
            pages->setVisible(!minimized.value(id, false));
        }
        tabBar->updateTabPaint(id);
    });

    QObject::connect(tabBar, &TabBarWidget::whenComponentMouseEnter,
                     [&](TabBarWidget *, TabId id, Component *component) {
        if (component->getComponentType() == lockComponentType && !component->isHidden()) {
            if (auto *button = qobject_cast<CustomButton *>(component))
                button->setIcon(QIcon(QStringLiteral(":/icons/unlock.png")));
            tabBar->updateTabPaint(id);
        }
    });
    QObject::connect(tabBar, &TabBarWidget::whenComponentMouseLeave,
                     [&](TabBarWidget *, TabId id, Component *component) {
        if (component->getComponentType() == lockComponentType && !component->isHidden()) {
            if (auto *button = qobject_cast<CustomButton *>(component))
                button->setIcon(QIcon(QStringLiteral(":/icons/lock.png")));
            tabBar->updateTabPaint(id);
        }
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
