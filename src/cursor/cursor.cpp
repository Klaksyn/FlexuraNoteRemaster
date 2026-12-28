#include "cursor.h"

QTextCursor Cursor::expandFullLink(QTextCursor cursor) {
    QString href = cursor.charFormat().anchorHref();

    if (href.isEmpty() && cursor.hasSelection()) {
        QTextCursor probe = cursor;
        probe.setPosition(cursor.selectionStart() + 1);
        href = probe.charFormat().anchorHref();

        if (!href.isEmpty()) {
            cursor = probe;
        }
    }

    if (href.isEmpty()) return cursor; // not a link

    int startPos = cursor.position();
    int endPos = cursor.position();

    QTextCursor scan = cursor;
    while (!scan.atBlockStart()) {
        scan.movePosition(QTextCursor::PreviousCharacter, QTextCursor::MoveAnchor);

        QTextCursor check = scan;
        check.movePosition(QTextCursor::NextCharacter, QTextCursor::MoveAnchor);
        if (check.charFormat().anchorHref() != href) {
            break;
        }
        startPos = scan.position();
    }

    scan = cursor;
    while (!scan.atBlockEnd()) {
        scan.movePosition(QTextCursor::NextCharacter, QTextCursor::MoveAnchor);
        if (scan.charFormat().anchorHref() != href) {
            break;
        }
        endPos = scan.position();
    }

    cursor.setPosition(startPos);
    cursor.setPosition(endPos, QTextCursor::KeepAnchor);

    return cursor;
}

bool Cursor::hadSelection(QTextCursor cursor) {
    return cursor.hasSelection();
}