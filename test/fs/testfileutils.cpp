#include "testfileutils.h"

#include <QString>
#include <QtTest>

#include "../src/fs/fileutils.h"

void testFileUtils::shouldGetFileName() {
    QString path = "";
#if defined(Q_OS_WIN)
    path = "C:\\Users\\Public\\Documents\\FlexuraNote\\Tests\\notes.txt";
#else
    path = "/home/user/documents/notes.txt";
#endif

    QCOMPARE(FileUtils::getFileName(path), QString("notes.txt"));

}


QTEST_MAIN(testFileUtils)