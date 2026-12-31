// mainwindow.h

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class QSplitter;
class QListWidget;
class QStackedWidget;
class PluginManager;
class StorageWorker;
class SqlRepository;
class AlarmCenter;
class ConfigPanel;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void onStorageInitialized(bool ok, const QString& error);
    void onPluginLoadFailed(const QString& fileName, const QString& error);

private:
    QSplitter* splitter_ = nullptr;
    QListWidget* nav_ = nullptr;
    QStackedWidget* stack_ = nullptr;
    PluginManager* pluginManager_ = nullptr;
    StorageWorker* storage_ = nullptr;
    SqlRepository* repo_ = nullptr;
    AlarmCenter* alarmCenter_ = nullptr;
    ConfigPanel* configPanel_ = nullptr;
    void initUI();
    void addPanel(const QString& name, QWidget* w);
};

#endif // MAINWINDOW_H


