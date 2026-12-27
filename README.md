# CustomTabBar

A custom Qt 6 tab bar designed with performance, flexibility, and smooth interactions in mind.

## Why I built this

While working on my upcoming DockingSystem project, I used `QTabBar` for docks and containers. Its tabs are identified by index, and indexes shift when tabs are removed or moved, so I had to keep fixing my dock bookkeeping by hand.

So I built CustomTabBar. Every tab gets a stable `TabId`, which makes it easy to keep each tab linked to its dock. I also wanted it to be reusable, with components you can build yourself.

## Features

- **Stable Tab IDs**: IDs survive reordering and removal
- **Viewport Rendering**: only visible tabs are laid out and painted
- **Pixmap Caching**: each visible tab is drawn from a cached image
- **Smooth Animations**: for adding, removing, hovering and selecting
- **Drag and Drop Reordering**: with a drop indicator
- **Edge Auto-Scroll**: the bar scrolls while you drag a tab to its edge
- **Component System**: build your own tab parts with the `Component` interface
- **Smart Visibility**: components show and hide automatically
- **Custom Styling**: colors, borders, spacing and font

## Guides

Click a section to open it.

<details>
<summary><b>How to create tabs</b></summary>

```cpp
#include "TabBar/TabBarWidget.h"
#include "TabBar/TabBarStyle.h"

auto *bar = new TabBarWidget(parent);   // fixed height: 35 px

auto tab = bar->createTab("main.cpp", QIcon(":/icons/cpp.png")); // icon may be QIcon()
TabId id = tab->getId();                // read the ID before moving the tab
bar->addTab(std::move(tab));

bar->setTabSelected(id, true);
```

Every tab gets a title and a close button. The default close icon is `:/icons/close_icon.png`, so add it to your Qt resources.

### What happens

1. `createTab()` builds a `std::unique_ptr<Tab>` with an optional icon, a title and a close button.
2. You still own the tab, so you can read its ID or set it up.
3. `addTab()` moves it into the bar. It does not select it.

### Full example

```cpp
auto *bar = new TabBarWidget(this);
auto *layout = new QVBoxLayout(this);
layout->addWidget(bar);

const QStringList files = {"main.cpp", "TabBar.h", "notes.md"};
for (const QString &file : files) {
    auto tab = bar->createTab(file);
    const TabId id = tab->getId();
    bar->addTab(std::move(tab));
    bar->setTabData(id, file);
}

bar->setTabSelected(bar->getIdByIndex(0));
```

</details>

<details>
<summary><b>How to manage tabs</b></summary>

```cpp
auto other = bar->createTab("notes.md", QIcon());
TabId otherId = other->getId();
bar->insertTab(std::move(other), 0);    // insert at an index; also selects it

bar->setTabTitle(id, "app.cpp");
bar->setTabIcon(id, QIcon(":/icons/new.png")); // only if the tab was created with an icon
bar->setTabData(id, QVariant("/path/app.cpp"));
QString path = bar->getTabData(id).toString();

TabId current = bar->getSelectedTabId(); // InvalidTabId if none
bar->jumpOnFirstTab();
bar->jumpOnLastTab();
bar->removeTab(otherId);                 // animated
```

Pass only IDs of tabs that exist in the bar.

### Look up tabs

| Call | Returns |
|---|---|
| `count()` | Number of tabs |
| `getIndexById(id)` | Current position of a tab |
| `getIdByIndex(index)` | ID at a position |
| `getTabById(id)` | `Tab*` owned by the bar |
| `getTabTitle(id)`, `getTabIcon(id)` | Title and icon |
| `getSelectedTabId()`, `getHoveredTabId()` | ID, or `InvalidTabId` |
| `isTabSelected(id)`, `isTabHovered(id)` | `bool` |

`isValidTabId()` only checks that an ID is not `InvalidTabId`. It does not check that the tab exists. An index must be from `0` to `count() - 1`.

### Select a neighbor before closing

Removing the selected tab does not select another one.

```cpp
if (bar->isTabSelected(id) && bar->count() > 1) {
    const int i = bar->getIndexById(id);
    bar->setTabSelected(bar->getIdByIndex(i > 0 ? i - 1 : i + 1));
}
bar->removeTab(id);
```

</details>

<details>
<summary><b>How to handle signals</b></summary>

```cpp
connect(bar, &TabBarWidget::whenTabSelected, this,
        [](TabId id, TabBarWidget *source) { /* show this dock */ });

connect(bar, &TabBarWidget::whenTabRemoved, this,
        [](TabId id, TabBarWidget *source) { /* close this dock */ });

connect(bar, &TabBarWidget::whenComponentPressed, this,
        [](TabBarWidget *source, TabId id, Component *component) { });
```

Others: `whenTabUnSelected`, `whenTabHovered`, `whenTabHovereLeave`, `whenComponentMouseEnter`, `whenComponentMouseLeave`.

`setTabSelected()` does not emit `whenTabSelected`; a mouse click does. The close button removes its tab and does not emit `whenComponentPressed`.

| Signal | Emitted when |
|---|---|
| `whenTabSelected` | A tab is pressed, before it is marked selected |
| `whenTabUnSelected` | A tab is about to lose selection |
| `whenTabHovered` | The pointer enters an unselected tab |
| `whenTabHovereLeave` | A hovered tab is no longer hovered |
| `whenTabRemoved` | The close animation has finished |

Inside `whenTabSelected`, use the `id` argument instead of `getSelectedTabId()`.

### Link tabs to docks

```cpp
QHash<TabId, QWidget *> docks;   // member of your container

connect(bar, &TabBarWidget::whenTabSelected, this,
        [this](TabId id, TabBarWidget *) {
            if (auto *dock = docks.value(id)) dock->raise();
        });

connect(bar, &TabBarWidget::whenTabRemoved, this,
        [this](TabId id, TabBarWidget *) {
            if (auto *dock = docks.take(id)) dock->deleteLater();
        });
```

</details>

<details>
<summary><b>How to add components</b></summary>

Give each kind of component its own type, then attach it to a tab.

```cpp
#include "CustomButton.h"

DECLARE_COMPONENT_TYPE(PinType);                  // once per kind, at file scope

auto *pin = new CustomButton();
pin->setIcon(QIcon(":/icons/pin.png"));
pin->setSize(QSize(18, 18));
pin->setBgColor(QColor());
pin->setClickable(true);
pin->setVisibility(Visibility::HoverAndActivated);
pin->setComponentType(PinType);
pin->show();

bar->setTabComponent(id, pin, ComponentSide::Right);
bar->updateTab(id);                      // recalculate width

connect(bar, &TabBarWidget::whenComponentPressed, this,
        [](TabBarWidget *, TabId id, Component *c) {
            if (c->getComponentType() == PinType) {
                bool pinned = c->getToggleState(); // flips on each press
            }
        });
```

Create one component instance per tab.

| Visibility | Shown when |
|---|---|
| `Always` | Always |
| `Hover` | Tab is hovered |
| `Activated` | Tab is selected |
| `HoverAndActivated` | Hovered or selected |
| `Manual` | You call `show()` / `hide()` |

### Change built-in parts

```cpp
if (auto *close = bar->getCloseButton(id)) {
    close->setIcon(QIcon(":/icons/my_close.png"));
    close->setBorderColor(QColor("#555555"));
    close->setBorderThickness(1);
    bar->updateTab(id);
}
```

### Find a component later

```cpp
Component *c = bar->getTabComponentByComponentType(id, PinType);
if (c) c->setToggleState(false);
bar->updateTab(id);
```

### Show or hide by hand

```cpp
pin->setVisibility(Visibility::Manual);
pin->show();             // or pin->hide()
bar->updateTab(id);      // resize and redraw
```

</details>

<details>
<summary><b>How to build your own component</b></summary>

**1. Declare a type** so you can recognise your component later.

```cpp
#include "TabBar/TabBarWidget.h"   // defines DECLARE_COMPONENT_TYPE

DECLARE_COMPONENT_TYPE(DotType);
```

**2. Implement the interface.** Subclass `Component` from `ComponentInterface.h`. Every pure virtual method must be overridden.

```cpp
class DotComponent : public Component
{
    Q_OBJECT

public:
    explicit DotComponent(QObject *parent = nullptr) : Component(parent) {}

    void paint(QPainter &p) override {
        p.save();
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(m_toggled ? QColor(Qt::green) : m_color);
        p.drawEllipse(m_rect);
        p.restore();
    }

    // Geometry and placement
    QSize getSize() const override { return m_size; }
    void setSize(QSize size) override { m_size = size; }
    QRect getRect() const override { return m_rect; }
    void setRect(const QRect &rect) override { m_rect = rect; }
    ComponentSide getComponentSide() const override { return m_side; }
    void setComponentSide(ComponentSide side) override { m_side = side; }

    // Visibility
    Visibility getVisibility() const override { return m_visibility; }
    void setVisibility(Visibility v) override { m_visibility = v; }
    void show() override { m_hidden = false; }
    void hide() override { m_hidden = true; }
    bool isHidden() const override { return m_hidden; }

    // Mouse and toggle
    bool isMouseOver() const override { return m_mouseOver; }
    void setMouseOver(bool f) override { m_mouseOver = f; }
    bool isClickable() const override { return m_clickable; }
    void setClickable(bool enable = true) override { m_clickable = enable; }
    bool getToggleState() const override { return m_toggled; }
    void setToggleState(bool state = false) override { m_toggled = state; }
    void flipToggleState() override { m_toggled = !m_toggled; }
    bool isDisableHideOnToggled() const override { return m_keepWhenToggled; }
    void disableHideOnToggled(bool disable = false) override { m_keepWhenToggled = disable; }

    // Color and type
    void setTextColor(const QColor &color) override { m_color = color; }
    ComponentType getComponentType() const override { return m_type; }
    void setComponentType(ComponentType type) override { m_type = type; }

private:
    QSize m_size{10, 10};
    QRect m_rect;
    QColor m_color = Qt::white;
    ComponentType m_type = 0;
    ComponentSide m_side = ComponentSide::Left;
    Visibility m_visibility = Visibility::Always;
    bool m_hidden = true;
    bool m_mouseOver = false;
    bool m_clickable = false;
    bool m_toggled = false;
    bool m_keepWhenToggled = false;
};
```

Put the class in its own header so CMake's `AUTOMOC` can process `Q_OBJECT`. The tab bar passes the current title color to `setTextColor()`, so the dot follows your style.

**3. Configure it and attach it to a tab.**

```cpp
auto *dot = new DotComponent();
dot->setComponentType(DotType);
dot->setVisibility(Visibility::Always);
dot->setClickable(true);
dot->show();

bar->setTabComponent(id, dot, ComponentSide::Left);
bar->updateTab(id);
```

**4. React to clicks.** The tab must be hovered or selected to receive them.

```cpp
connect(bar, &TabBarWidget::whenComponentPressed, this,
        [](TabBarWidget *, TabId id, Component *c) {
            if (c->getComponentType() == DotType) {
                // your action
            }
        });
```

### How the tab bar uses your methods

| Method | Used for |
|---|---|
| `getSize()` | Tab width and layout |
| `setRect()` | Position inside the tab, starting from the tab's top-left |
| `paint()` | Drawing into the tab's cached image |
| `isClickable()` | Whether a press reaches the component |
| `flipToggleState()` | Called on every press |

After you change a component's data yourself, call `bar->updateTab(id)` to redraw it.

</details>

<details>
<summary><b>How to customize style, borders and selection</b></summary>

The style is shared by **all** tab bars. Edit it, then call `updateTabBar()` to redraw.

```cpp
TabBarStyle &style = bar->getTabBarStyle();

// Background and text
style.colors.background    = QColor("#1e1e1e");
style.colors.title         = QColor("#aaaaaa");

// Selection
style.colors.selected      = QColor("#2d2d30");
style.colors.selectedTitle = QColor("#ffffff");

// Hover
style.colors.hover         = QColor("#37373d");
style.colors.hoverTitle    = QColor("#ffffff");

// Borders
style.colors.border         = QColor("#333333");
style.colors.selectedBorder = QColor("#007acc");
style.colors.hoverBorder    = QColor("#555555");
style.borders                 = BorderSide::Left | BorderSide::Bottom;
style.metrics.borderThickness = 2;

// Spacing
style.metrics.paddingLeftRight = 8;
style.metrics.tabSpacing       = 2;

// Drag indicators
style.colors.placeTabIndicatore       = QColor("#007acc");
style.colors.autoScrollEdgeIndicatore = QColor("#ffaa00");
style.colors.outOfViewPortIndicatore  = QColor("#666666");

bar->updateTabBar();
```

Change the font with `bar->setTabFont(QFont("Inter", 10));`.

### Choose which borders to draw

Each side is a bit flag, so combine any sides with `|`.

```cpp
TabBarStyle &style = bar->getTabBarStyle();

style.borders = BorderSide::Bottom;                        // bottom only
style.borders = BorderSide::Left | BorderSide::Bottom;     // left + bottom
style.borders = BorderSide::Bottom | BorderSide::Top;      // bottom + top
style.borders = BorderSide::Left | BorderSide::Right
              | BorderSide::Top;                           // open bottom
style.borders = BorderSide::Left | BorderSide::Right
              | BorderSide::Top | BorderSide::Bottom;      // full box

bar->updateTabBar();                                       // redraw
```

The same sides apply to normal, selected and hovered tabs. Only the color changes, using `border`, `selectedBorder` and `hoverBorder`.

</details>

## Mouse controls

- Wheel: scroll tabs
- Drag a tab: reorder
- Hold an edge scroll button: left button scrolls slowly, right button faster

## License

MIT# CustomTabBar

A custom Qt 6 tab bar designed with performance, flexibility, and smooth interactions in mind.

## Why I built this

While working on my upcoming DockingSystem project, I used `QTabBar` for docks and containers. Its tabs are identified by index, and indexes shift when tabs are removed or moved, so I had to keep fixing my dock bookkeeping by hand.

So I built CustomTabBar. Every tab gets a stable `TabId`, which makes it easy to keep each tab linked to its dock. I also wanted it to be reusable, with components you can build yourself.

## Features

- **Stable Tab IDs**: IDs survive reordering and removal
- **Viewport Rendering**: only visible tabs are laid out and painted
- **Pixmap Caching**: each visible tab is drawn from a cached image
- **Smooth Animations**: for adding, removing, hovering and selecting
- **Drag and Drop Reordering**: with a drop indicator
- **Edge Auto-Scroll**: the bar scrolls while you drag a tab to its edge
- **Component System**: build your own tab parts with the `Component` interface
- **Smart Visibility**: components show and hide automatically
- **Custom Styling**: colors, borders, spacing and font

## Guides

Click a section to open it.

<details>
<summary><b>How to create tabs</b></summary>

```cpp
#include "TabBar/TabBarWidget.h"
#include "TabBar/TabBarStyle.h"

auto *bar = new TabBarWidget(parent);   // fixed height: 35 px

auto tab = bar->createTab("main.cpp", QIcon(":/icons/cpp.png")); // icon may be QIcon()
TabId id = tab->getId();                // read the ID before moving the tab
bar->addTab(std::move(tab));

bar->setTabSelected(id, true);
```

Every tab gets a title and a close button. The default close icon is `:/icons/close_icon.png`, so add it to your Qt resources.

### What happens

1. `createTab()` builds a `std::unique_ptr<Tab>` with an optional icon, a title and a close button.
2. You still own the tab, so you can read its ID or set it up.
3. `addTab()` moves it into the bar. It does not select it.

### Full example

```cpp
auto *bar = new TabBarWidget(this);
auto *layout = new QVBoxLayout(this);
layout->addWidget(bar);

const QStringList files = {"main.cpp", "TabBar.h", "notes.md"};
for (const QString &file : files) {
    auto tab = bar->createTab(file);
    const TabId id = tab->getId();
    bar->addTab(std::move(tab));
    bar->setTabData(id, file);
}

bar->setTabSelected(bar->getIdByIndex(0));
```

</details>

<details>
<summary><b>How to manage tabs</b></summary>

```cpp
auto other = bar->createTab("notes.md", QIcon());
TabId otherId = other->getId();
bar->insertTab(std::move(other), 0);    // insert at an index; also selects it

bar->setTabTitle(id, "app.cpp");
bar->setTabIcon(id, QIcon(":/icons/new.png")); // only if the tab was created with an icon
bar->setTabData(id, QVariant("/path/app.cpp"));
QString path = bar->getTabData(id).toString();

TabId current = bar->getSelectedTabId(); // InvalidTabId if none
bar->jumpOnFirstTab();
bar->jumpOnLastTab();
bar->removeTab(otherId);                 // animated
```

Pass only IDs of tabs that exist in the bar.

### Look up tabs

| Call | Returns |
|---|---|
| `count()` | Number of tabs |
| `getIndexById(id)` | Current position of a tab |
| `getIdByIndex(index)` | ID at a position |
| `getTabById(id)` | `Tab*` owned by the bar |
| `getTabTitle(id)`, `getTabIcon(id)` | Title and icon |
| `getSelectedTabId()`, `getHoveredTabId()` | ID, or `InvalidTabId` |
| `isTabSelected(id)`, `isTabHovered(id)` | `bool` |

`isValidTabId()` only checks that an ID is not `InvalidTabId`. It does not check that the tab exists. An index must be from `0` to `count() - 1`.

### Select a neighbor before closing

Removing the selected tab does not select another one.

```cpp
if (bar->isTabSelected(id) && bar->count() > 1) {
    const int i = bar->getIndexById(id);
    bar->setTabSelected(bar->getIdByIndex(i > 0 ? i - 1 : i + 1));
}
bar->removeTab(id);
```

</details>

<details>
<summary><b>How to handle signals</b></summary>

```cpp
connect(bar, &TabBarWidget::whenTabSelected, this,
        [](TabId id, TabBarWidget *source) { /* show this dock */ });

connect(bar, &TabBarWidget::whenTabRemoved, this,
        [](TabId id, TabBarWidget *source) { /* close this dock */ });

connect(bar, &TabBarWidget::whenComponentPressed, this,
        [](TabBarWidget *source, TabId id, Component *component) { });
```

Others: `whenTabUnSelected`, `whenTabHovered`, `whenTabHovereLeave`, `whenComponentMouseEnter`, `whenComponentMouseLeave`.

`setTabSelected()` does not emit `whenTabSelected`; a mouse click does. The close button removes its tab and does not emit `whenComponentPressed`.

| Signal | Emitted when |
|---|---|
| `whenTabSelected` | A tab is pressed, before it is marked selected |
| `whenTabUnSelected` | A tab is about to lose selection |
| `whenTabHovered` | The pointer enters an unselected tab |
| `whenTabHovereLeave` | A hovered tab is no longer hovered |
| `whenTabRemoved` | The close animation has finished |

Inside `whenTabSelected`, use the `id` argument instead of `getSelectedTabId()`.

### Link tabs to docks

```cpp
QHash<TabId, QWidget *> docks;   // member of your container

connect(bar, &TabBarWidget::whenTabSelected, this,
        [this](TabId id, TabBarWidget *) {
            if (auto *dock = docks.value(id)) dock->raise();
        });

connect(bar, &TabBarWidget::whenTabRemoved, this,
        [this](TabId id, TabBarWidget *) {
            if (auto *dock = docks.take(id)) dock->deleteLater();
        });
```

</details>

<details>
<summary><b>How to add components</b></summary>

Give each kind of component its own type, then attach it to a tab.

```cpp
#include "CustomButton.h"

DECLARE_COMPONENT_TYPE(PinType);                  // once per kind, at file scope

auto *pin = new CustomButton();
pin->setIcon(QIcon(":/icons/pin.png"));
pin->setSize(QSize(18, 18));
pin->setBgColor(QColor());
pin->setClickable(true);
pin->setVisibility(Visibility::HoverAndActivated);
pin->setComponentType(PinType);
pin->show();

bar->setTabComponent(id, pin, ComponentSide::Right);
bar->updateTab(id);                      // recalculate width

connect(bar, &TabBarWidget::whenComponentPressed, this,
        [](TabBarWidget *, TabId id, Component *c) {
            if (c->getComponentType() == PinType) {
                bool pinned = c->getToggleState(); // flips on each press
            }
        });
```

Create one component instance per tab.

| Visibility | Shown when |
|---|---|
| `Always` | Always |
| `Hover` | Tab is hovered |
| `Activated` | Tab is selected |
| `HoverAndActivated` | Hovered or selected |
| `Manual` | You call `show()` / `hide()` |

### Change built-in parts

```cpp
if (auto *close = bar->getCloseButton(id)) {
    close->setIcon(QIcon(":/icons/my_close.png"));
    close->setBorderColor(QColor("#555555"));
    close->setBorderThickness(1);
    bar->updateTab(id);
}
```

### Find a component later

```cpp
Component *c = bar->getTabComponentByComponentType(id, PinType);
if (c) c->setToggleState(false);
bar->updateTab(id);
```

### Show or hide by hand

```cpp
pin->setVisibility(Visibility::Manual);
pin->show();             // or pin->hide()
bar->updateTab(id);      // resize and redraw
```

</details>

<details>
<summary><b>How to build your own component</b></summary>

**1. Declare a type** so you can recognise your component later.

```cpp
#include "TabBar/TabBarWidget.h"   // defines DECLARE_COMPONENT_TYPE

DECLARE_COMPONENT_TYPE(DotType);
```

**2. Implement the interface.** Subclass `Component` from `ComponentInterface.h`. Every pure virtual method must be overridden.

```cpp
class DotComponent : public Component
{
    Q_OBJECT

public:
    explicit DotComponent(QObject *parent = nullptr) : Component(parent) {}

    void paint(QPainter &p) override {
        p.save();
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(m_toggled ? QColor(Qt::green) : m_color);
        p.drawEllipse(m_rect);
        p.restore();
    }

    // Geometry and placement
    QSize getSize() const override { return m_size; }
    void setSize(QSize size) override { m_size = size; }
    QRect getRect() const override { return m_rect; }
    void setRect(const QRect &rect) override { m_rect = rect; }
    ComponentSide getComponentSide() const override { return m_side; }
    void setComponentSide(ComponentSide side) override { m_side = side; }

    // Visibility
    Visibility getVisibility() const override { return m_visibility; }
    void setVisibility(Visibility v) override { m_visibility = v; }
    void show() override { m_hidden = false; }
    void hide() override { m_hidden = true; }
    bool isHidden() const override { return m_hidden; }

    // Mouse and toggle
    bool isMouseOver() const override { return m_mouseOver; }
    void setMouseOver(bool f) override { m_mouseOver = f; }
    bool isClickable() const override { return m_clickable; }
    void setClickable(bool enable = true) override { m_clickable = enable; }
    bool getToggleState() const override { return m_toggled; }
    void setToggleState(bool state = false) override { m_toggled = state; }
    void flipToggleState() override { m_toggled = !m_toggled; }
    bool isDisableHideOnToggled() const override { return m_keepWhenToggled; }
    void disableHideOnToggled(bool disable = false) override { m_keepWhenToggled = disable; }

    // Color and type
    void setTextColor(const QColor &color) override { m_color = color; }
    ComponentType getComponentType() const override { return m_type; }
    void setComponentType(ComponentType type) override { m_type = type; }

private:
    QSize m_size{10, 10};
    QRect m_rect;
    QColor m_color = Qt::white;
    ComponentType m_type = 0;
    ComponentSide m_side = ComponentSide::Left;
    Visibility m_visibility = Visibility::Always;
    bool m_hidden = true;
    bool m_mouseOver = false;
    bool m_clickable = false;
    bool m_toggled = false;
    bool m_keepWhenToggled = false;
};
```

Put the class in its own header so CMake's `AUTOMOC` can process `Q_OBJECT`. The tab bar passes the current title color to `setTextColor()`, so the dot follows your style.

**3. Configure it and attach it to a tab.**

```cpp
auto *dot = new DotComponent();
dot->setComponentType(DotType);
dot->setVisibility(Visibility::Always);
dot->setClickable(true);
dot->show();

bar->setTabComponent(id, dot, ComponentSide::Left);
bar->updateTab(id);
```

**4. React to clicks.** The tab must be hovered or selected to receive them.

```cpp
connect(bar, &TabBarWidget::whenComponentPressed, this,
        [](TabBarWidget *, TabId id, Component *c) {
            if (c->getComponentType() == DotType) {
                // your action
            }
        });
```

### How the tab bar uses your methods

| Method | Used for |
|---|---|
| `getSize()` | Tab width and layout |
| `setRect()` | Position inside the tab, starting from the tab's top-left |
| `paint()` | Drawing into the tab's cached image |
| `isClickable()` | Whether a press reaches the component |
| `flipToggleState()` | Called on every press |

After you change a component's data yourself, call `bar->updateTab(id)` to redraw it.

</details>

<details>
<summary><b>How to customize style, borders and selection</b></summary>

The style is shared by **all** tab bars. Edit it, then call `updateTabBar()` to redraw.

```cpp
TabBarStyle &style = bar->getTabBarStyle();

// Background and text
style.colors.background    = QColor("#1e1e1e");
style.colors.title         = QColor("#aaaaaa");

// Selection
style.colors.selected      = QColor("#2d2d30");
style.colors.selectedTitle = QColor("#ffffff");

// Hover
style.colors.hover         = QColor("#37373d");
style.colors.hoverTitle    = QColor("#ffffff");

// Borders
style.colors.border         = QColor("#333333");
style.colors.selectedBorder = QColor("#007acc");
style.colors.hoverBorder    = QColor("#555555");
style.borders               = BorderSide::Bottom;  // Left, Right, Top, Bottom
style.metrics.borderThickness = 2;

// Spacing
style.metrics.paddingLeftRight = 8;
style.metrics.tabSpacing       = 2;

// Drag indicators
style.colors.placeTabIndicatore       = QColor("#007acc");
style.colors.autoScrollEdgeIndicatore = QColor("#ffaa00");
style.colors.outOfViewPortIndicatore  = QColor("#666666");

bar->updateTabBar();
```

Change the font with `bar->setTabFont(QFont("Inter", 10));`.

</details>

## Mouse controls

- Wheel: scroll tabs
- Drag a tab: reorder
- Hold an edge scroll button: left button scrolls slowly, right button faster

## License

MIT