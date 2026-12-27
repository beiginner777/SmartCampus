#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

class IProtocolCodec;
class QPluginLoader;

// 插件管理器：QPluginLoader 扫描插件目录，加载实现 IProtocolCodec 的插件。
// 内置 FrameCodecV1 作为默认回退，任何插件加载失败都隔离、不崩溃、回退内置。
class PluginManager : public QObject {
    Q_OBJECT
public:
    explicit PluginManager(QObject* parent = nullptr);
    ~PluginManager() override;

    void loadPlugins(const QString& dir);  // 扫描 dir 下的插件并加载

    QList<IProtocolCodec*> codecs() const;              // 内置 + 已加载插件
    IProtocolCodec* codecByName(const QString& name) const;
    QStringList loadErrors() const;                     // 本次加载的失败列表

signals:
    void pluginLoadFailed(const QString& fileName, const QString& error);

private:
    IProtocolCodec* builtin_;            // 内置 FrameCodecV1（回退）
    QList<IProtocolCodec*> plugins_;     // 已加载插件实例
    QList<QPluginLoader*> loaders_;      // 持有 loader 保证生命周期
    QStringList loadErrors_;
};
