#include "paletti.h"

#include <QAction>
#include <QCoreApplication>
#include <QKeyEvent>
#include <QLineEdit>
#include <QListWidget>
#include <QVBoxLayout>

Komentopaletti::Komentopaletti(const QList<QAction *> &toiminnot, QWidget *parent)
    : QDialog(parent, Qt::Popup | Qt::FramelessWindowHint), toiminnot_(toiminnot)
{
    auto *l = new QVBoxLayout(this);
    l->setContentsMargins(8, 8, 8, 8);
    haku_ = new QLineEdit(this);
    haku_->setPlaceholderText(QStringLiteral("Type a command…"));
    lista_ = new QListWidget(this);
    l->addWidget(haku_);
    l->addWidget(lista_);
    haku_->installEventFilter(this);
    connect(haku_, &QLineEdit::textChanged, this, &Komentopaletti::suodata);
    connect(haku_, &QLineEdit::returnPressed, this, &Komentopaletti::suorita);
    connect(lista_, &QListWidget::itemActivated, this, &Komentopaletti::suorita);
    resize(460, 360);
    if (parent)
        move(parent->mapToGlobal(QPoint((parent->width() - width()) / 2, 60)));
    suodata(QString());
}

void Komentopaletti::suodata(const QString &t)
{
    lista_->clear();
    for (QAction *a : toiminnot_) {
        const QString nimi = a->text().remove(u'&');
        if (nimi.isEmpty() || !a->isEnabled() || (!t.isEmpty() && !nimi.contains(t, Qt::CaseInsensitive)))
            continue;
        const QString nappi = a->shortcut().toString(QKeySequence::NativeText);
        auto *i = new QListWidgetItem(nappi.isEmpty() ? nimi : nimi + QStringLiteral("    ") + nappi, lista_);
        i->setData(Qt::UserRole, QVariant::fromValue(static_cast<void *>(a)));
    }
    lista_->setCurrentRow(0);
}

void Komentopaletti::suorita()
{
    QListWidgetItem *i = lista_->currentItem();
    if (!i)
        return;
    auto *a = static_cast<QAction *>(i->data(Qt::UserRole).value<void *>());
    accept();
    a->trigger();
}

bool Komentopaletti::eventFilter(QObject *o, QEvent *e)
{
    // Nuolet hakukentässä liikuttavat listaa: koko paletti toimii kirjoittamatta hiirellä.
    if (o == haku_ && e->type() == QEvent::KeyPress) {
        const int k = static_cast<QKeyEvent *>(e)->key();
        if (k == Qt::Key_Down || k == Qt::Key_Up || k == Qt::Key_PageDown || k == Qt::Key_PageUp) {
            QCoreApplication::sendEvent(lista_, e);
            return true;
        }
    }
    return QDialog::eventFilter(o, e);
}
