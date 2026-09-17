#include <QApplication>
#include <QMainWindow>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QStackedWidget>
#include <QFileIconProvider>
#include <QFileInfo>
#include <QTemporaryFile>
#include <QDir>
#include <QHash>
#include <qglobal.h>
#include <qicon.h>
#include <qobject.h>
#include <qsize.h>

#include "TabBar/CustomButton.h"
#include "TabBar/TabBarWidget.h"
#include "TabBar/TabBarStyle.h"
#include "TabBar/TabComponents.h"

// Returns OS-native file icons using QFileIconProvider
QIcon getNativeIconForFile(const QString &fileName)
{
    static QFileIconProvider provider;
    QString ext = QFileInfo(fileName).suffix().toLower();

    // 1. Check for custom overrides/fallbacks (e.g., if OS doesn't have an icon for a specific extension)
    // You can load local SVG/PNG files here: QIcon(":/icons/python.svg")
    static const QHash<QString, QString> customIconPaths = {
        // {"py", ":/icons/python.svg"},
        // {"css", ":/icons/css.svg"}
    };

    if (customIconPaths.contains(ext)) {
        return QIcon(customIconPaths[ext]);
    }

    // 2. Query OS MIME-type registry using a temporary file name
    // QFileIconProvider needs a valid extension format to resolve system file associations
    QString tempPath = QDir::tempPath() + "/dummy_file." + ext;
    QFileInfo dummyInfo(tempPath);

    return provider.icon(dummyInfo);
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QMainWindow mainWindow;
    mainWindow.setWindowTitle("Custom TabBarWidget Demo - Native File Icons");
    mainWindow.resize(850, 500);

    QWidget *centralWidget = new QWidget(&mainWindow);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    // --- Control Panel ---
    QWidget *controlPanel = new QWidget();
    QHBoxLayout *controlLayout = new QHBoxLayout(controlPanel);
    controlLayout->setContentsMargins(0, 0, 0, 0);

    QPushButton *btnAddTab = new QPushButton("Add File Tab");
    QPushButton *btnRemoveTab = new QPushButton("Remove Current Tab");
    QPushButton *btnMinimizeTab = new QPushButton("Set Minimize Tab");

    controlLayout->addWidget(btnAddTab);
    controlLayout->addWidget(btnRemoveTab);
    controlLayout->addWidget(btnMinimizeTab);
    controlLayout->addStretch();

    mainLayout->addWidget(controlPanel);

    // --- Custom TabBar Widget ---
    TabBarWidget *tabBar = new TabBarWidget();
    tabBar->setTabCloseble(true);
    tabBar->setCloseButtonIcon(QIcon(":/icons/close_icon.png"));
    mainLayout->addWidget(tabBar);

    // --- Content View ---
    QStackedWidget *contentStack = new QStackedWidget();
    contentStack->setStyleSheet("QStackedWidget { border: 1px solid #3c3c3c; background-color: #1e1e1e; }");
    mainLayout->addWidget(contentStack);
    
    mainWindow.setCentralWidget(centralWidget);

    auto createPage = [](const QString &text) -> QWidget* {
        QLabel *label = new QLabel(text);
        label->setAlignment(Qt::AlignCenter);
        label->setStyleSheet("QLabel { color: #cccccc; font-size: 18px; font-weight: bold; }");
        return label;
    };


    QHash<TabId, QWidget*> tabPages;

    ComponentType MinimizeType=tabBar->initComponentType();


    auto addNewTab = [&](const QString &fileName) {
        // Fetch real system icon for the file type
        QIcon fileIcon = getNativeIconForFile(fileName);

        TabId newId = tabBar->addTab(fileName, fileIcon);

        QWidget *page = createPage("Editing: " + fileName);
        contentStack->addWidget(page);
        tabPages.insert(newId, page);

        CustomButton* compo2=new CustomButton();
        compo2->setIcon(QIcon(":/icons/collapse.png"));
        compo2->setVisibility(Visibility::Manual);
        compo2->setSize(QSize(20,20));
        compo2->setComponentType(MinimizeType);
        compo2->hide();
        //compo2->setClickable();
        tabBar->setTabComponent(newId, compo2);

        QObject::connect(compo2, &TabComponents::whenPressed, [&](TabId id, TabComponents* component) {
            if (tabPages.contains(id)) {
            CustomButton* c=qobject_cast<CustomButton*>(component);
            c->hide();
            tabBar->updateTabPaint(id);
            }
        });

        QObject::connect(compo2, &TabComponents::whenMouseEnter, [&](TabId id, TabComponents* component) {
            if (tabPages.contains(id)) {
            CustomButton* c=qobject_cast<CustomButton*>(component);
            //c->hide();
            c->setIcon(QIcon(":/icons/collapse.png"));
            tabBar->updateTabPaint(id);
            }
        });


        QObject::connect(compo2, &TabComponents::whenMouseLeave, [&](TabId id, TabComponents* component) {
            if (tabPages.contains(id)) {
            CustomButton* c=qobject_cast<CustomButton*>(component);
            //c->hide();
            c->setIcon(QIcon(""));
            tabBar->updateTabPaint(id);
            }
        });
        //tabBar->setSelectedTab(newId);
    };

    // Load tabs with various extensions
    //addNewTab("script.py");
    //addNewTab("styles.css");
    //addNewTab("main.cpp");
    //addNewTab("index.html");
    //addNewTab("config.json");
    //addNewTab("document.pdf");
    //addNewTab("archive.zip");

    // --- Signal Connections ---

    CustomButton* compo=new CustomButton();
    compo->setIcon(QIcon(":/icons/zoom_out.png"));
    compo->setSize(QSize(20,20));
    compo->setVisibility(Visibility::HoverAndSelected);
    compo->setClickable();
    
    tabBar->setSharedTabComponent(compo,ComponentSide::Right);
    
    CustomButton* compo1=new CustomButton();
    compo1->setIcon(QIcon(":/icons/error.png"));
    compo1->setSize(QSize(20,20));
    compo1->setVisibility(Visibility::HoverAndSelected);
    compo1->setClickable();
    
    tabBar->setSharedTabComponent(compo1,ComponentSide::Right);
    
    
    QObject::connect(tabBar, &TabBarWidget::whenTabSelected, [&](TabId id, TabBarWidget*) {
        if (tabPages.contains(id)) {
            contentStack->setCurrentWidget(tabPages[id]);
        }
    });



    QObject::connect(tabBar, &TabBarWidget::whenCloseButtonPressed, [&](TabId id, CustomButton*) {
        if (tabPages.contains(id)) {
            QWidget *page = tabPages.take(id);
            contentStack->removeWidget(page);
            delete page;
        }
    });


    QObject::connect(compo, &TabComponents::whenMouseEnter, [&](TabId id, TabComponents* component) {
        if (tabPages.contains(id)) {
        CustomButton* c=qobject_cast<CustomButton*>(component);
            c->setIcon(QIcon(":/icons/error.png"));
            //c->setSize(QSize(20,20));
            tabBar->updateTabPaint(id);
        }
    });


    QObject::connect(compo, &TabComponents::whenMouseLeave, [&](TabId id, TabComponents* component) {
        if (tabPages.contains(id)) {
        CustomButton* c=qobject_cast<CustomButton*>(component);
        c->setIcon(QIcon(":/icons/zoom_out.png"));
        //c->setSize(QSize(18,18));
          
        tabBar->updateTabPaint(id);

        }
    });
        QObject::connect(compo1, &TabComponents::whenMouseEnter, [&](TabId id, TabComponents* component) {
        if (tabPages.contains(id)) {
        CustomButton* c=qobject_cast<CustomButton*>(component);
            c->setIcon(QIcon(":/icons/zoom_out.png"));
            //c->setSize(QSize(20,20));
            tabBar->updateTabPaint(id);
        }
    });


    QObject::connect(compo1, &TabComponents::whenMouseLeave, [&](TabId id, TabComponents* component) {
        if (tabPages.contains(id)) {
        CustomButton* c=qobject_cast<CustomButton*>(component);
        c->setIcon(QIcon(":/icons/error.png"));
        //c->setSize(QSize(18,18));
          
        tabBar->updateTabPaint(id);

        }
    });

    QObject::connect(tabBar, &TabBarWidget::whenCloseButtonMouseEnter, [&](TabId id, CustomButton*) {
        if (tabPages.contains(id)) {
        tabBar->setCloseButtonIcon(QIcon(":/icons/close_orange_icon.png"));
        }
    });

    QObject::connect(tabBar, &TabBarWidget::whenCloseButtonMouseLeave, [&](TabId id, CustomButton*) {
        if (tabPages.contains(id)) {
        tabBar->setCloseButtonIcon(QIcon(":/icons/close_icon.png"));
        }
    });


    static const QStringList sampleFiles = {
        "app.js", "data.sql", "image.png", "build.cmake", "notes.md", "server.go"
    };
    static int fileIdx = 0;

    QObject::connect(btnAddTab, &QPushButton::clicked, [&]() {
        QString fileName = sampleFiles[fileIdx % sampleFiles.size()];
        fileIdx++;
        addNewTab(fileName);
    });

    QObject::connect(btnRemoveTab, &QPushButton::clicked, [&]() {
        TabId activeId = tabBar->getSelectedTabId();
        if (activeId != InvalidTabId) {
            tabBar->removeTab(activeId);
            if (tabPages.contains(activeId)) {
                QWidget *page = tabPages.take(activeId);
                contentStack->removeWidget(page);
                delete page;
            }
        }
    });

    QObject::connect(btnMinimizeTab, &QPushButton::clicked, [&]() {
        TabId activeId = tabBar->getSelectedTabId();
        if (activeId != InvalidTabId) {
            //tabBar->removeTab(activeId);
            auto compow=tabBar->getTabComponentByComponentType(activeId,MinimizeType);
            compow->show();
            tabBar->updateTabPaint(activeId);
        }
    });

    mainWindow.show();
    return app.exec();
}
