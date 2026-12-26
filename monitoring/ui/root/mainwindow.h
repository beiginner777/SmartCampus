// mainwindow.h

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class QSplitter;
class QListWidget;
class QStackedWidget;
class PluginManager;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private:
    QSplitter* splitter_ = nullptr;
    QListWidget* nav_ = nullptr;
    QStackedWidget* stack_ = nullptr;
    PluginManager* pluginManager_ = nullptr;
    void initUI();
    void addPanel(const QString& name, QWidget* w);
};

#endif // MAINWINDOW_H


