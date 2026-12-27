/**
 * CustomTabBar demo
 *
 * Build and run (from the project root):
 *     cmake -S . -B build
 *     cmake --build build
 * Then run the demo executable from the build folder.
 *
 * Needs Qt 6 Widgets. The icons under ":/icons/" must be in your .qrc file.
 *
 * Shows:
 *   1. Creating, inserting and removing tabs
 *   2. Linking each tab to a page by its TabId
 *   3. Adding custom components (lock and maximize buttons)
 *   4. Reacting to tab and component signals
 *   5. Choosing which borders are drawn
 */
#include <QApplication>
#include <QFileIconProvider>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHash>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

#include "ComponentInterface.h"
#include "CustomButton.h"
#include "TabBar/TabBarStyle.h"
#include "TabBar/TabBarWidget.h"

// Returns the system icon for a file name (the file does not need to exist).
static QIcon nativeFileIcon(const QString &fileName)
{
    static QFileIconProvider provider;
    return provider.icon(QFileInfo(fileName));
}

// Creates a clickable 18x18 button component. It stays hidden until shown.
static CustomButton *makeButton(const QString &iconPath, ComponentType type)
{
    auto *button = new CustomButton();
    button->setIcon(QIcon(iconPath));
    button->setSize(QSize(18, 18));
    button->setVisibility(Visibility::Manual);   // we decide when it shows
    button->setComponentType(type);              // used to find it later
    button->setClickable(true);
    return button;
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // ---------------- Window and toolbar ----------------
    QMainWindow window;
    window.setWindowTitle("CustomTabBar demo");
    window.resize(980, 580);

    auto *central = new QWidget(&window);
    auto *layout = new QVBoxLayout(central);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(10);
    window.setCentralWidget(central);

    auto *controls = new QHBoxLayout();
    auto *addButton = new QPushButton("Add tab");
    auto *insertButton = new QPushButton("Insert at 4");
    auto *closeButton = new QPushButton("Close selected");
    auto *lockButton = new QPushButton("Lock selected");
    auto *maximizeButton = new QPushButton("Show maximize");
    auto *bulkButton = new QPushButton("Add 1000 tabs");
    auto *selectEdit = new QLineEdit();
    selectEdit->setPlaceholderText("Select by TabId");

    for (QWidget *w : std::initializer_list<QWidget *>{
             addButton, insertButton, closeButton, lockButton,
             maximizeButton, bulkButton, selectEdit})
        controls->addWidget(w);
    controls->addStretch();
    layout->addLayout(controls);

    // ---------------- Tab bar and pages -----------------
    auto *tabBar = new TabBarWidget();
    layout->addWidget(tabBar);

    // Borders are bit flags, so combine any sides with |
    TabBarStyle style = tabBar->getTabBarStyle();
    style.borders = BorderSide::Top | BorderSide::Bottom;
    tabBar->setTabBarStyle(style);

    auto *pages = new QStackedWidget();
    pages->setStyleSheet("QStackedWidget { border: 1px solid #46515c; background: #20252b; }");
    layout->addWidget(pages, 1);

    // ---------------- Component types -------------------
    // Declare once per kind of component.
    DECLARE_COMPONENT_TYPE(LockType);
    DECLARE_COMPONENT_TYPE(MaximizeType);

    // TabId never changes, so it is a safe key for your own data.
    QHash<TabId, QWidget *> tabPages;

    const QStringList examples = {"main.cpp", "app.js", "data.sql",
                                  "image.png", "build.cmake", "notes.md"};
    int nextExample = 0;
    auto nextName = [&] { return examples.at(nextExample++ % examples.size()); };

    // ---------------- Helpers ---------------------------
    auto showPage = [&](TabId id) {
        if (QWidget *page = tabPages.value(id))
            pages->setCurrentWidget(page);
    };

    auto showComponent = [&](TabId id, ComponentType type, bool visible) {
        tabBar->setTabComponentVisibleAfterAnimation(id, type, visible);
    };

    // setTabSelected() emits no whenTabSelected, so update the page here.
    auto selectTab = [&](TabId id) {
        tabBar->setTabSelected(id);
        showPage(id);
        tabBar->updateTab(id);
    };

    // index < 0 appends the tab, otherwise inserts it there.
    auto addTab = [&](const QString &fileName, int index = -1) -> TabId {
        // 1. Create the tab and read its ID before moving it
        auto tab = tabBar->createTab(fileName, nativeFileIcon(fileName));
        const TabId id = tab->getId();

        // 2. Create the page first: insertTab() emits whenTabSelected
        auto *page = new QLabel("Content page for " + fileName);
        page->setAlignment(Qt::AlignCenter);
        page->setStyleSheet("color: #e5e7eb; font-size: 20px;");
        pages->addWidget(page);
        tabPages.insert(id, page);

        // 3. Hand the tab to the tab bar
        if (index < 0)
            tabBar->addTab(std::move(tab));
        else
            tabBar->insertTab(std::move(tab), qMin(index, tabBar->count()));

        // 4. Attach the components
        auto *lock = makeButton(":/icons/lock.png", LockType);
        lock->disableHideOnToggled(false);      // a click can dismiss it

        auto *maximize = makeButton(":/icons/maximize.png", MaximizeType);
        maximize->disableHideOnToggled(false);   

        tabBar->setTabComponent(id, lock, ComponentSide::Left);
        tabBar->setTabComponent(id, maximize, ComponentSide::Left);


        return id;
    };

    // ---------------- Toolbar actions -------------------
    QObject::connect(addButton, &QPushButton::clicked, &window,
                     [&] { addTab(nextName()); });

    QObject::connect(insertButton, &QPushButton::clicked, &window,
                     [&] { addTab(nextName(), 4); });

    QObject::connect(bulkButton, &QPushButton::clicked, &window, [&] {
        for (int i = 0; i < 1000; ++i)
            addTab(nextName());
    });

    // The page is deleted in whenTabRemoved, after the close animation.
    QObject::connect(closeButton, &QPushButton::clicked, &window, [&] {
        const TabId id = tabBar->getSelectedTabId();
        if (id != InvalidTabId)
            tabBar->removeTab(id);
    });

    // Adds the lock icon. It is only visual and does not block closing.
    QObject::connect(lockButton, &QPushButton::clicked, &window, [&] {
        const TabId id = tabBar->getSelectedTabId();
        if (id == InvalidTabId)
            return;
        if (auto *lock = tabBar->getTabComponentByComponentType(id, LockType)) {
            lock->setToggleState(false);
            showComponent(id, LockType, true);
            tabBar->updateTab(id);
        }
    });

    QObject::connect(maximizeButton, &QPushButton::clicked, &window, [&] {
        const TabId id = tabBar->getSelectedTabId();
        if (id == InvalidTabId)
            return;
        showComponent(id, MaximizeType, true);
        tabBar->updateTab(id);
    });

    // Press Enter to select a tab by its ID (IDs start at 100).
    QObject::connect(selectEdit, &QLineEdit::returnPressed, &window, [&] {
        bool ok = false;
        const TabId id = selectEdit->text().toUInt(&ok);
        if (ok && tabPages.contains(id))   // never pass an unknown ID
            selectTab(id);
    });

    // ---------------- Tab signals -----------------------
    QObject::connect(tabBar, &TabBarWidget::whenTabSelected, &window,
                     [&](TabId id, TabBarWidget *) {
        showPage(id);
        showComponent(id, MaximizeType, true);
    });

    QObject::connect(tabBar, &TabBarWidget::whenTabUnSelected, &window,
                     [&](TabId id, TabBarWidget *) {
        showComponent(id, MaximizeType, false);
    });

    QObject::connect(tabBar, &TabBarWidget::whenTabHovered, &window,
                     [&](TabId id, TabBarWidget *) {
        showComponent(id, MaximizeType, true);
    });

    QObject::connect(tabBar, &TabBarWidget::whenTabHovereLeave, &window,
                     [&](TabId id, TabBarWidget *) {
        showComponent(id, MaximizeType, false);
    });

    QObject::connect(tabBar, &TabBarWidget::whenTabRemoved, &window,
                     [&](TabId id, TabBarWidget *) {
        if (QWidget *page = tabPages.take(id)) {
            pages->removeWidget(page);
            delete page;
        }
    });

    // ---------------- Component signals -----------------
    // Changes a component's icon to match what it is and whether it is hovered.
    auto updateIcon = [&](Component *component, bool hovered) {
        auto *button = qobject_cast<CustomButton *>(component);
        if (!button)
            return;
        const ComponentType type = button->getComponentType();

        if (type == LockType) {
            button->setIcon(QIcon(hovered ? ":/icons/unlock.png" : ":/icons/lock.png"));
        } else if (type == MaximizeType) {
            // While hovered, preview what a click will do
            const bool restore = button->getToggleState() != hovered;
            button->setIcon(QIcon(restore ? ":/icons/unmaximize.png" : ":/icons/maximize.png"));
        } else if (type == tabBar->getCloseButtonType()) {
            button->setIcon(QIcon(hovered ? ":/icons/close_orange_icon.png"
                                          : ":/icons/close_icon.png"));
        }
    };

    QObject::connect(tabBar, &TabBarWidget::whenComponentMouseEnter, &window,
                     [&](TabBarWidget *bar, TabId id, Component *component) {
        updateIcon(component, true);
        bar->updateTab(id);
    });

    QObject::connect(tabBar, &TabBarWidget::whenComponentMouseLeave, &window,
                     [&](TabBarWidget *bar, TabId id, Component *component) {
        updateIcon(component, false);
        bar->updateTab(id);
    });

    // The close button is handled by the tab bar and does not arrive here.
    QObject::connect(tabBar, &TabBarWidget::whenComponentPressed, &window,
                     [&](TabBarWidget *bar, TabId id, Component *component) {
        if (component->getComponentType() == LockType)
            showComponent(id, LockType, false);        // click unlocks
        else if (component->getComponentType() == MaximizeType)
            updateIcon(component, false);              // show the new state
        bar->updateTab(id);
    });

    // Start with one selected tab
    selectTab(addTab("first.cpp"));

    window.show();
    return app.exec();
}