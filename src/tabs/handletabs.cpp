#include "handletabs.h"
#include "../fs/fileutils.h"

#include <QVBoxLayout>
#include <QTextEdit>

HandleTabs::HandleTabs(QTabWidget* tabWidget, InfoBar* infoBar) :
    m_tabWidget(tabWidget),
    m_infoBar(infoBar) {

    initButtons();
}

//==========================================================
//                          Add
//==========================================================
void HandleTabs::addNewTab() {
    addNewTab("", "", false);
}

void HandleTabs::addNewTab(const QString& filePath,
                           const QString &text,
                           const bool isRawMode) {
    QString tabTitle = filePath.isEmpty() ? "Untitled" : FileUtils::getFileName(filePath);

    QWidget *newTab = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(newTab);
    layout->setContentsMargins(0, 0, 0, 0);

    QTextEdit *editor = new QTextEdit(newTab);


    QFont font = editor->font();
    int zoom = JSON::getValueFromSetting("zoom").toInt();
    if (zoom > 0) {
        font.setPointSize(zoom);
        editor->setFont(font);
    }

    QString fileExtension = FileUtils::getFileExtension(filePath);
    if (!text.isEmpty()) {
        if (fileExtension == "md" || fileExtension == "markdown" && !isRawMode) {
            editor->setMarkdown(text);
        } else if (fileExtension == "html" && !isRawMode) {
            editor->setProperty("originalHtml", text);
            editor->setHtml(text);
        } else {
            editor->setPlainText(text);
        }
    }

    layout->addWidget(editor);

    m_tabWidget->addTab(newTab, tabTitle);
    m_tabWidget->setCurrentWidget(newTab);

    auto updateButtons = [this](const QTextCharFormat& fmt) {
        if (m_btnBold)      m_btnBold->setChecked(fmt.fontWeight() >= QFont::Bold);
        if (m_btnItalic)    m_btnItalic->setChecked(fmt.fontItalic());
        if (m_btnUnderline) m_btnUnderline->setChecked(fmt.fontUnderline());
        if (m_btnStrikeOut) m_btnStrikeOut->setChecked(fmt.fontStrikeOut());
    };

    connect(editor, &QTextEdit::currentCharFormatChanged, this, updateButtons);

    connect(editor, &QTextEdit::selectionChanged, this, [editor, updateButtons]() {
        QTextCursor cursor = editor->textCursor();

        if (cursor.hasSelection()) {
            cursor.setPosition(cursor.selectionStart() + 1);
        }

        updateButtons(cursor.charFormat());
    });


    editor->setFocus();
    emit editorCreated(editor);
}

void HandleTabs::initButtons() {
    QWidget* mainWin = m_tabWidget->window();
    if (!mainWin) return;

    m_btnBold      = mainWin->findChild<QAbstractButton*>("btnBold");
    m_btnItalic    = mainWin->findChild<QAbstractButton*>("btnItalic");
    m_btnUnderline = mainWin->findChild<QAbstractButton*>("btnUnderline");
    m_btnStrikeOut = mainWin->findChild<QAbstractButton*>("btnStrikeOut");
}

//==========================================================
//                          Name and Index
//==========================================================
int HandleTabs::getIndexCurrentTab() {
    return m_tabWidget->currentIndex();
}

void HandleTabs::setNameTab(const int &index, const QString &name) {
    m_tabWidget->setTabText(index, name);
}

//==========================================================
//                          Close
//==========================================================
void HandleTabs::closeTab(const int& index) {
    if (index < 0 || index >= m_tabWidget->count())
        return;

    QWidget* tabWidget = m_tabWidget->widget(index);

    m_infoBar->clearPath(index);
    m_tabWidget->removeTab(index);

    if (tabWidget)
        tabWidget->deleteLater();
}

void HandleTabs::closeCurrentTab() {
    int currentIndex = m_tabWidget->currentIndex();

    closeTab(currentIndex);
}

QTextEdit* HandleTabs::getCurrentEditor() {
    QWidget* currentTab = m_tabWidget->currentWidget();
    if (!currentTab) return nullptr;

    return currentTab->findChild<QTextEdit*>();
}

