#ifndef COMMANDSLISTVIEW_H
#define COMMANDSLISTVIEW_H

#include <QMainWindow>
#include <QObject>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QListView>
#include <QStringListModel>
#include <QPushButton>
#include <QCloseEvent>

class CommandsListView : public QMainWindow
{
    Q_OBJECT
public:
    CommandsListView(const QStringList& commands, QWidget *parent = nullptr);
    ~CommandsListView();

    void highlightCurrentLine(int lineNumber);
    void refreshCommandList(const QStringList& newCommands);

signals:
    void pauseScriptRequested();
    void stopScriptRequested();
    void windowHidden();

protected:
    void closeEvent(QCloseEvent *event) ;

private slots:
    void onPauseClicked();
    void onStopClicked();
    void onHideClicked();

private:
    QListView *listView;
    QStringListModel *model;
    QStringList commandList;
    QPushButton *pauseButton;
    QPushButton *stopButton;
    QPushButton *hideButton;
};

#endif // COMMANDSLISTVIEW_H
