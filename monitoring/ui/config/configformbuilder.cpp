#include "configformbuilder.h"

#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QJsonArray>
#include <QLineEdit>
#include <QSpinBox>

ConfigFormBuilder::ConfigFormBuilder(QWidget* parent) : QWidget(parent) {
    form_ = new QFormLayout(this);
}

void ConfigFormBuilder::build(const QJsonObject& schema) {
    widgets_.clear();
    types_.clear();

    const QJsonArray fields = schema.value(QStringLiteral("fields")).toArray();
    for (const QJsonValue& fv : fields) {
        const QJsonObject f = fv.toObject();
        const QString name = f.value(QStringLiteral("name")).toString();
        const QString type = f.value(QStringLiteral("type")).toString();
        const QString label = f.value(QStringLiteral("label")).toString();
        const QJsonValue def = f.value(QStringLiteral("default"));

        QWidget* w = nullptr;
        if (type == QLatin1String("int")) {
            auto* spin = new QSpinBox(this);
            spin->setRange(f.value(QStringLiteral("min")).toInt(def.toInt()),
                           f.value(QStringLiteral("max")).toInt(def.toInt()));
            spin->setValue(def.toInt());
            w = spin;
        } else if (type == QLatin1String("double")) {
            auto* spin = new QDoubleSpinBox(this);
            spin->setRange(f.value(QStringLiteral("min")).toDouble(def.toDouble()),
                           f.value(QStringLiteral("max")).toDouble(def.toDouble()));
            spin->setDecimals(2);
            spin->setValue(def.toDouble());
            w = spin;
        } else if (type == QLatin1String("bool")) {
            auto* cb = new QCheckBox(this);
            cb->setChecked(def.toBool());
            w = cb;
        } else {  // string 及其它，回退到单行输入
            auto* le = new QLineEdit(def.toString(), this);
            w = le;
        }

        form_->addRow(label, w);
        widgets_.insert(name, w);
        types_.insert(name, type);
    }
}

QJsonObject ConfigFormBuilder::values() const {
    QJsonObject obj;
    for (auto it = widgets_.constBegin(); it != widgets_.constEnd(); ++it) {
        const QString name = it.key();
        const QString type = types_.value(name);
        const QWidget* w = it.value();

        if (type == QLatin1String("int")) {
            obj.insert(name, static_cast<const QSpinBox*>(w)->value());
        } else if (type == QLatin1String("double")) {
            obj.insert(name, static_cast<const QDoubleSpinBox*>(w)->value());
        } else if (type == QLatin1String("bool")) {
            obj.insert(name, static_cast<const QCheckBox*>(w)->isChecked());
        } else {
            obj.insert(name, static_cast<const QLineEdit*>(w)->text());
        }
    }
    return obj;
}

void ConfigFormBuilder::setValues(const QJsonObject& values) {
    for (auto it = widgets_.constBegin(); it != widgets_.constEnd(); ++it) {
        const QString name = it.key();
        if (!values.contains(name)) {
            continue;
        }
        const QString type = types_.value(name);
        QWidget* w = it.value();
        const QJsonValue v = values.value(name);

        if (type == QLatin1String("int")) {
            static_cast<QSpinBox*>(w)->setValue(v.toInt());
        } else if (type == QLatin1String("double")) {
            static_cast<QDoubleSpinBox*>(w)->setValue(v.toDouble());
        } else if (type == QLatin1String("bool")) {
            static_cast<QCheckBox*>(w)->setChecked(v.toBool());
        } else {
            static_cast<QLineEdit*>(w)->setText(v.toString());
        }
    }
}

void ConfigFormBuilder::setReadOnly(bool readOnly) {
    for (QWidget* w : widgets_) {
        w->setEnabled(!readOnly);
    }
}
