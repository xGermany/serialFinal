#include "commandslistview.h"
#include <QMainWindow>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QPushButton>
#include <QWidget>

CommandsListView::CommandsListView(const QStringList& commands, QWidget *parent)
    : QMainWindow(parent), commandList(commands)
{
    setWindowTitle("Script Commands View");
    resize(400, 800);

    QWidget *centralWidget = new QWidget;
    setCentralWidget(centralWidget);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);

    // Create button layout
    QHBoxLayout *buttonLayout = new QHBoxLayout();

    pauseButton = new QPushButton("⏸️ Pause");
    stopButton = new QPushButton("⏹️ Stop");
    hideButton = new QPushButton("👁️ Hide");

    // Style the buttons
    QString buttonStyle =
        "QPushButton {"
        "    font-weight: bold;"
        "    padding: 6px;"
        "    border-radius: 4px;"
        "    margin: 2px;"
        "}"
        "QPushButton:hover {"
        "    background-color: #e0e0e0;"
        "}";

    pauseButton->setStyleSheet(buttonStyle + "QPushButton { background-color: #ffa500; color: white; }");
    stopButton->setStyleSheet(buttonStyle + "QPushButton { background-color: #ff4444; color: white; }");
    hideButton->setStyleSheet(buttonStyle + "QPushButton { background-color: #666666; color: white; }");

    // Add buttons to layout
    buttonLayout->addWidget(pauseButton);
    buttonLayout->addWidget(stopButton);
    buttonLayout->addWidget(hideButton);
    buttonLayout->addStretch();

    // Create list view
    listView = new QListView;
    model = new QStringListModel(this);
    model->setStringList(commandList);
    listView->setModel(model);

    // Better styling
    listView->setFont(QFont("Consolas", 10));
    listView->setAlternatingRowColors(true);
    listView->setStyleSheet(
        "QListView {"
        "    background-color: #f8f8f8;"
        "    alternate-background-color: #f0f0f0;"
        "    selection-background-color: #0078d4;"
        "    selection-color: white;"
        "}"
        );

    // Add widgets to main layout
    mainLayout->addLayout(buttonLayout);
    mainLayout->addWidget(listView);

    // Connect signals
    connect(pauseButton, &QPushButton::clicked, this, &CommandsListView::onPauseClicked);
    connect(stopButton, &QPushButton::clicked, this, &CommandsListView::onStopClicked);
    connect(hideButton, &QPushButton::clicked, this, &CommandsListView::onHideClicked);
}

CommandsListView::~CommandsListView() {}

void CommandsListView::highlightCurrentLine(int lineNumber) {
    if (lineNumber >= 0 && lineNumber < commandList.size()) {
        QModelIndex index = model->index(lineNumber);
        listView->setCurrentIndex(index);
        listView->scrollTo(index, QAbstractItemView::PositionAtCenter);

        // Highlight with different color
        listView->setStyleSheet(
            "QListView {"
            "    background-color: #f8f8f8;"
            "    alternate-background-color: #f0f0f0;"
            "    selection-background-color: #28a745;"
            "    selection-color: white;"
            "}"
            );

        setWindowTitle(QString("Script Commands View - Line %1").arg(lineNumber + 1));
    }
}

void CommandsListView::refreshCommandList(const QStringList& newCommands) {
    commandList = newCommands;
    model->setStringList(commandList);
    listView->clearSelection();
}

void CommandsListView::onPauseClicked() {
    pauseButton->setText(pauseButton->text() == "⏸️ Pause" ? "▶️ Resume" : "⏸️ Pause");
    emit pauseScriptRequested();
}

void CommandsListView::onStopClicked() {
    stopButton->setEnabled(false);
    pauseButton->setEnabled(false);
    emit stopScriptRequested();
}

void CommandsListView::onHideClicked() {
    hide();
    emit windowHidden();
}

void CommandsListView::closeEvent(QCloseEvent *event) {
    emit windowHidden();
    event->accept();
}
