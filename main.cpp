#include <QApplication>
#include <QMainWindow>
#include <QVBoxLayout>
#include <QLabel>
#include <qfont.h>
#include <qobject.h>
#include <qstyle.h>
#include "Debug.hpp"
#include "TabBarWidget.h"
#include "TabComponents.h"
#include <CustomButton.h>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // Create main window
    QMainWindow mainWindow;
    mainWindow.setWindowTitle("TabBarWidget Example");
    mainWindow.setGeometry(100, 100, 800, 400);

    // Create central widget and layout
    QWidget *centralWidget = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(centralWidget);
    layout->setContentsMargins(0, 0, 0, 0);
    
    // Create TabBarWidget
    TabBarWidget *tabBar = new TabBarWidget();
    tabBar->setTabCloseble();
    
        
    // Add example tabs
    tabBar->setTabFont(QFont("JetBrains Mono", 11));
    int s=tabBar->addTab("Home Test St", QIcon(QApplication::style()->standardIcon(QStyle::SP_FileIcon)));
    tabBar->addTab("Settings", QIcon(QApplication::style()->standardIcon(QStyle::SP_FileIcon)));
    tabBar->addTab("About", QIcon());
    tabBar->addTab("Profile Pic OKOKOKOK", QIcon());
    for (int i=0;i<10;i++){
        tabBar->addTab("INFY", QIcon(QApplication::style()->standardIcon(QStyle::SP_FileIcon)));
    }    

    tabBar->setTabCloseble(true);

        
    CustomButton* testButton=new CustomButton();
    testButton->setIcon(QApplication::style()->standardIcon(QStyle::SP_TrashIcon));
    testButton->setVisibility(Visibility::HoverAndSelected);
    tabBar->setSharedTabComponent(testButton,ComponentSide::Right);




    
    // Add content area placeholder
    QLabel *contentLabel = new QLabel("Tab content goes here");
    contentLabel->setAlignment(Qt::AlignCenter);
    contentLabel->setStyleSheet("background-color: #2d2d2d; color: white; font-size: 16px;");



    // Add widgets to layout
    layout->addWidget(tabBar);
    layout->addWidget(contentLabel, 1);

    mainWindow.setCentralWidget(centralWidget);

    // Set application style
    mainWindow.setStyleSheet("background-color: #1e1e1e;");

    mainWindow.show();

    return app.exec();
}
