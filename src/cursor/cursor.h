#pragma once

#include <QTextCursor>
#include <QTextEdit>

namespace Cursor {
    QTextCursor expandFullLink(QTextCursor cursor);
    bool hadSelection(QTextCursor cursor);
}