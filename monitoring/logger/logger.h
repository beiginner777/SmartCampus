#pragma once

#include <QString>

// 日志系统：spdlog 引擎 + qInstallMessageHandler 桥接。
// 运行日志（spdlog 落盘）与业务数据（SQLite）分离——本模块只负责运行日志。
namespace logger {

// 初始化日志系统：注册控制台 + 按天/按大小滚动的文件 sink，并接管 Qt 的 qDebug/qWarning/qCritical/qFatal
// logDir：日志目录；为空时默认取「exe 上一级目录/logs」（即构建目录 build/logs/）
void init(const QString& logDir = QString());

// 刷新并关闭日志系统
void shutdown();

}  // namespace logger
