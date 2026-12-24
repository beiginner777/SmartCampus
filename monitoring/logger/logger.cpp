#include "logger.h"

#include <QCoreApplication>
#include <QDir>
#include <QMessageLogContext>
#include <QtGlobal>

#include <cstdlib>

#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

#include "daily_rotating_file_sink.h"

namespace logger {

namespace {

// 日志文件：logs/monitoring.log，按天 + 按大小滚动（每天一个文件，10MB × 10 份）
constexpr int kMaxFileSize = 10 * 1024 * 1024;
constexpr int kMaxFiles = 10;

// QtMsgType → spdlog level
spdlog::level::level_enum toSpdlogLevel(QtMsgType type) {
    switch (type) {
    case QtDebugMsg:     return spdlog::level::debug;
    case QtInfoMsg:      return spdlog::level::info;
    case QtWarningMsg:   return spdlog::level::warn;
    case QtCriticalMsg:  return spdlog::level::err;
    case QtFatalMsg:     return spdlog::level::critical;
    }
    return spdlog::level::info;
}

// 接管 Qt 的 qDebug/qWarning/qCritical/qFatal，转发给 spdlog
void qtMessageHandler(QtMsgType type, const QMessageLogContext& ctx, const QString& msg) {
    const auto level = toSpdlogLevel(type);
    if (ctx.file) {
        spdlog::log(level, "[{}:{}] {}", ctx.file, ctx.line, msg.toStdString());
    } else {
        spdlog::log(level, "{}", msg.toStdString());
    }
    if (type == QtFatalMsg) {
        std::abort();  // qFatal 语义：终止进程
    }
}

}  // namespace

void init(const QString& logDir) {
    // 为空则默认取 exe 上一级的 logs/（即构建目录 build/logs/），避免随工作目录漂移
    const QString dir = logDir.isEmpty()
        ? QDir::cleanPath(QCoreApplication::applicationDirPath() + QStringLiteral("/../logs"))
        : logDir;
    QDir().mkpath(dir);

    auto console = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
    auto file = std::make_shared<DailyRotatingFileSink>(
        (dir + QStringLiteral("/monitoring.log")).toStdString(), kMaxFileSize, kMaxFiles);

    spdlog::sinks_init_list sinks{console, file};
    auto logger = std::make_shared<spdlog::logger>("app", sinks);
    logger->set_level(spdlog::level::debug);
    logger->flush_on(spdlog::level::err);

    spdlog::set_default_logger(logger);
    spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] [%n] [%t] %v");

    qInstallMessageHandler(qtMessageHandler);
}

void shutdown() {
    spdlog::shutdown();
}

}  // namespace logger
