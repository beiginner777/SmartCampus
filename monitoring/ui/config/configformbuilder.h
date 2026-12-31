#pragma once

#include <QHash>
#include <QJsonObject>
#include <QWidget>

class QFormLayout;

// 根据 JSON schema 动态渲染表单；typed 控件自带范围约束（前端预校验第一道）。
// schema 格式：
//   {"fields": [ {"name","type"(int/double/bool/string),"label","min","max","default"}, ... ]}
class ConfigFormBuilder : public QWidget {
public:
    explicit ConfigFormBuilder(QWidget* parent = nullptr);

    void build(const QJsonObject& schema);       // 按 schema 渲染表单（一次性）
    QJsonObject values() const;                  // 收集当前表单值
    void setValues(const QJsonObject& values);   // 回填表单
    void setReadOnly(bool readOnly);             // admin 门禁：只读/可编辑

private:
    QFormLayout* form_ = nullptr;
    QHash<QString, QWidget*> widgets_;   // 字段名 → 控件
    QHash<QString, QString> types_;      // 字段名 → 类型
};
