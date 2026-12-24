#pragma once

#include <spdlog/details/file_helper.h>
#include <spdlog/sinks/base_sink.h>

#include <ctime>
#include <mutex>
#include <string>

// 按天 + 按大小滚动的文件 sink（基于 spdlog 的 base_sink + file_helper 扩展）。
// 命名（以 logs/monitoring.log 为例）：
//   按天   logs/monitoring_2026-12-21.log
//   按大小 logs/monitoring_2026-12-21.1.log / .2.log ...
// 跨天自动回到索引 0；一天内文件数超过 max_files 则回绕覆盖最旧。
class DailyRotatingFileSink final : public spdlog::sinks::base_sink<std::mutex> {
public:
    DailyRotatingFileSink(std::string base_filename, size_t max_size, size_t max_files)
        : base_filename_(base_filename)
        , max_size_(max_size)
        , max_files_(max_files)
    {
    }

protected:
    void sink_it_(const spdlog::details::log_msg& msg) override {
        spdlog::memory_buf_t formatted;
        base_sink<std::mutex>::formatter_->format(msg, formatted);

        const std::string date = today_date();
        if (!file_opened_ || date != current_date_) {
            current_date_ = date;
            current_index_ = 0;
            open_current_(/*truncate=*/false);  // 首次/跨天：续写或新建
            file_opened_ = true;
            current_size_ = file_helper_.size();  // 读现有大小，跨启动累计
        } else if (current_size_ + formatted.size() > max_size_) {
            current_index_ = (current_index_ + 1) % max_files_;
            open_current_(/*truncate=*/true);   // 按大小旋转：覆盖（含回绕覆盖最旧）
            current_size_ = 0;
        }

        file_helper_.write(formatted);
        current_size_ += formatted.size();
    }

    void flush_() override {
        file_helper_.flush();
    }

private:
    static std::string today_date() {
        const std::time_t t = std::time(nullptr);
        char buf[16];
        std::strftime(buf, sizeof(buf), "%Y-%m-%d", std::localtime(&t));
        return buf;
    }

    std::string build_filename() const {
        auto [stem, ext] = spdlog::details::file_helper::split_by_extension(base_filename_);
        std::string name = stem + "_" + current_date_ + ext;
        if (current_index_ > 0) {
            name = stem + "_" + current_date_ + "." + std::to_string(current_index_) + ext;
        }
        return name;
    }

    void open_current_(bool truncate) {
        file_helper_.close();
        file_helper_.open(build_filename(), truncate);
    }

    std::string base_filename_;
    size_t max_size_;
    size_t max_files_;
    std::string current_date_;
    size_t current_index_ = 0;
    size_t current_size_ = 0;   // 当前文件累计字节数（避免 filesize 的缓冲滞后）
    bool file_opened_ = false;  // 首次写才懒打开文件
    spdlog::details::file_helper file_helper_;
};
