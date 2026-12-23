#pragma once

#include <QObject>
#include <QThread>

// 线程统一管理基类：继承它，worker 就自动拥有「独立线程 + 生命周期管理」。
// 子类的槽、以及 onStarted() 都会在这个独立线程里执行。
//
// 用法：
//   class MyWorker : public BaseWorker {
//       Q_OBJECT
//   protected:
//       void onStarted() override { /* 在线程内初始化 */ }
//   public slots:
//       void doWork() { /* 在线程内执行 */ }
//   };
//   MyWorker w;
//   w.start();   // 之后 w 的槽都在独立线程执行
//   w.stop();    // 退出事件循环并等待线程结束（析构时也会自动调用）
class BaseWorker : public QObject {
public:
    ~BaseWorker() override { stop(); }

    void start() {
        moveToThread(&thread_); // 将当前对象的所有权转移给thread_运行的线程，但是无法转移成员的所在线程（除非单独迁移）
        connect(&thread_, &QThread::started, this, &BaseWorker::onStarted); // 连接跨线程的信号与槽
        thread_.start();
    }

    void stop() {
        if (thread_.isRunning()) {
            thread_.quit(); // 异步请求退出当前线程的事件循环
            thread_.wait(); // 同步等待事件循环退出，保证在清理线程资源的时候，事件循环已经退出（也就是没有任务在当前线程执行）
        }
    }

    bool isRunning() const { return thread_.isRunning(); }
    QThread* thread() { return &thread_; }

protected:
    virtual void onStarted() {}  // 子类在其线程内做初始化

private:
    QThread thread_; // 不随moveToThread迁移
};
