#pragma once

#include <QLineEdit>
#include <QWidget>

namespace printedge::ui::pages {

class ManualServerStep : public QWidget {
    Q_OBJECT

public:
    explicit ManualServerStep(QWidget* parent = nullptr);

    void prepare(const QString& fallbackEndpoint);

signals:
    void backRequested();
    void serverSubmitted(const QString& host, quint16 port);

private:
    void submit();

    QLineEdit* endpointEdit_ = nullptr;
};

} // namespace printedge::ui::pages
