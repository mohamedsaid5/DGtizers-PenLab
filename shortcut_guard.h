#pragma once
#include <QApplication>
#include <QWindow>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QWidget>

// Discard only Qt actions addressed to the foreground test window. Raw Input,
// ink and WinTab stay on their normal routes. Do not store or translate keys.
namespace shortcut_guard {
inline bool relevant(QEvent *e, bool fullScreen) {
    switch(e->type()){
    case QEvent::ShortcutOverride:
    case QEvent::KeyPress:
    case QEvent::KeyRelease:
        return !(fullScreen && static_cast<QKeyEvent*>(e)->key()==Qt::Key_Escape);
    case QEvent::Shortcut:
        return !(fullScreen && static_cast<QShortcutEvent*>(e)->key()==QKeySequence(Qt::Key_Escape));
    case QEvent::ContextMenu:
    case QEvent::Wheel:
        return true;
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonRelease:
    case QEvent::MouseButtonDblClick:
        return static_cast<QMouseEvent*>(e)->button()!=Qt::LeftButton;
    default:
        return false;
    }
}
inline bool foreground(QWidget *lab){
    return QApplication::activeWindow()==lab && !QApplication::activeModalWidget();
}
inline bool stop(QWidget *lab, QObject *receiver, QEvent *event){
    if(!foreground(lab))return false;
    // A shortcut's receiver can be the QShortcut itself. Include the children
    // of the device picker, but leave other top-level windows alone.
    for(auto *o=receiver;o;o=o->parent()){
        if(o==lab || o==lab->windowHandle()){
            event->accept(); // Explicit acceptance prevents Qt resolving a shortcut.
            return true;
        }
        if(auto *w=qobject_cast<QWidget*>(o))
            if(w->isWindow() && w->windowType()!=Qt::Popup)return false;
    }
    return false;
}
}
