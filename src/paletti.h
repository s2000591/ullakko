#pragma once
// Komentopaletti (Ctrl+K): kaikki toiminnot nimellä haettavissa, pikanäppäin näkyy vieressä.

#include <QDialog>

class QAction;
class QLineEdit;
class QListWidget;

class Komentopaletti : public QDialog {
    Q_OBJECT
public:
    Komentopaletti(const QList<QAction *> &toiminnot, QWidget *parent);

protected:
    bool eventFilter(QObject *o, QEvent *e) override;

private:
    void suodata(const QString &t);
    void suorita();

    QList<QAction *> toiminnot_;
    QLineEdit *haku_;
    QListWidget *lista_;
};
