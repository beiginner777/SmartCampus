#include "pluginmanager.h"

#include <QDebug>
#include <QDir>
#include <QJsonObject>
#include <QPluginLoader>

#include "FrameCodecV1.h"
#include "IProtocolCodec.h"

PluginManager::PluginManager(QObject* parent) : QObject(parent) {
    builtin_ = new FrameCodecV1();
}

PluginManager::~PluginManager() {
    delete builtin_;
    for (QPluginLoader* loader : loaders_) {
        // 一个插件可能被多个 QPluginLoader 实例同时引用。只有当所有实例都调用了 unload()，才去卸载插件
        loader->unload();
    }
    qDeleteAll(loaders_);
    // 插件实例是QPluginLoader创建并持有的，调用 loader->unload()（或 loader 析构）时，Qt 会自动删掉那个插件实例
    // qDeleteAll(plugins_);
}

void PluginManager::loadPlugins(const QString& dir) {
    const QDir pluginDir(dir);
    if (!pluginDir.exists()) {
        qWarning() << "插件目录不存在:" << dir;
        return;
    }

    const QStringList files = pluginDir.entryList(
        QStringList{QStringLiteral("*.dll"), QStringLiteral("*.so")}, QDir::Files);
    for (const QString& fileName : files) {
        auto* loader = new QPluginLoader(pluginDir.absoluteFilePath(fileName));

        // 读元数据（不执行插件代码）
        const QJsonObject meta = loader->metaData();
        const QJsonObject md = meta.value(QStringLiteral("MetaData")).toObject();
        qInfo() << "发现插件元数据:" << fileName
                << "name=" << md.value(QStringLiteral("name")).toString()
                << "version=" << md.value(QStringLiteral("version")).toString()
                << "type=" << md.value(QStringLiteral("type")).toString();

        // 加载插件，返回插件实例
        QObject* instance = loader->instance();
        if (!instance) {
            const QString err = loader->errorString();
            qWarning() << "插件加载失败:" << fileName << err;
            loadErrors_.append(fileName + QStringLiteral(": ") + err);
            emit pluginLoadFailed(fileName, err);
            delete loader;
            continue;  // 隔离：单个插件失败不影响其它插件和内置
        }

        auto* codec = qobject_cast<IProtocolCodec*>(instance);
        if (!codec) {
            qWarning() << "非 IProtocolCodec 插件，跳过:" << fileName;
            loadErrors_.append(fileName + QStringLiteral(": 非 IProtocolCodec 插件"));
            emit pluginLoadFailed(fileName, QStringLiteral("非 IProtocolCodec 插件"));
            loader->unload();
            delete loader;
            continue;
        }

        plugins_.append(codec);
        loaders_.append(loader);

        qInfo() << "已加载插件:" << codec->name() << codec->version();
    }
}

QList<IProtocolCodec*> PluginManager::codecs() const {
    QList<IProtocolCodec*> all;
    all.append(builtin_);
    all.append(plugins_);
    return all;
}

IProtocolCodec* PluginManager::codecByName(const QString& name) const {
    for (IProtocolCodec* c : codecs()) {
        if (c && c->name() == name) {
            return c;
        }
    }
    return nullptr;
}

QStringList PluginManager::loadErrors() const {
    return loadErrors_;
}
