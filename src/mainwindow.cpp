#include <QWidget>
#include <QLabel>
#include <QProcess>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QKeySequence>
#include <QStatusBar>
#include <QTabBar>
#include <QRegularExpression>
#include <QFontComboBox>
#include <QTimer>
#include <QUrl>
#include <QDesktopServices>
#include <QColorDialog>
#include <QSignalBlocker>

#include "mainwindow.h"
#include "link/addlinkdialog.h"
#include "ui_mainwindow.h"
#include "qfiledialog.h"

#include "json/json.h"
#include "cursor/cursor.h"
#include "tabs/handletabs.h"
#include "fs/fs.h"
#include "fs/fileutils.h"
#include "alerts/alerts.h"
#include "log/log.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    textEdit = ui->textEdit;

    ui->tabWidget->setTabsClosable(true);

    infoBar = std::make_unique<InfoBar>(ui->pathLabel, ui->notificationLabel, ui->lengthLinesLabel, ui->LnColPosLabel,
                                        ui->zoomLabel, ui->encodingLabel);
    handleTabs = std::make_unique<HandleTabs>(ui->tabWidget, infoBar.get());
    infoBar->setHandleTabs(handleTabs.get());

    textColor = std::make_unique<TextColor>();
    fs = std::make_unique<FS>(this, handleTabs.get(), infoBar.get());
    textFormatter = std::make_unique<TextFormatter>();

    Alerts::setDefaultParent(this);

    connect(ui->tabWidget, &QTabWidget::tabCloseRequested, this, &MainWindow::onTabCloseRequested);
    // Checking the tab change
    connect(ui->tabWidget, &QTabWidget::currentChanged, this, &MainWindow::onTabChanged);
    // Checking the movement of tabs
    connect(ui->tabWidget->tabBar(), &QTabBar::tabMoved, this, &MainWindow::onTabMoved);

    // init find && replace text edit && fontComboBox
    ui->searchWidget->hide();
    ui->replaceWidget->hide();
    ui->fontWidget->hide();

    // path event
    ui->pathLabel->installEventFilter(this);
    ui->pathLabel->setCursor(Qt::PointingHandCursor);

    // setting status bar
    ui->statusBar->addPermanentWidget(ui->pathLabel, 1);
    ui->statusBar->addPermanentWidget(ui->notificationLabel, 2);
    ui->statusBar->addPermanentWidget(ui->lengthLinesLabel, 3);
    ui->statusBar->addPermanentWidget(ui->LnColPosLabel, 4);
    ui->statusBar->addPermanentWidget(ui->zoomLabel, 5);
    ui->statusBar->addPermanentWidget(ui->encodingLabel, 6);

    //-----------------------------------------------------------
    // search menu
    //-----------------------------------------------------------
    TextSearcherContext searcherCtx;
    searcherCtx.searchWidget = ui->searchWidget;
    searcherCtx.searchMenu = new QMenu(this);
    searcherCtx.lineEditSearch = ui->lineEditSearch;
    searcherCtx.editor = handleTabs->getCurrentEditor();

    searcherCtx.caseSensitiveAct = searcherCtx.searchMenu->addAction("Case sensitive");
    searcherCtx.caseSensitiveAct->setCheckable(true);

    searcherCtx.wholeWordsAct = searcherCtx.searchMenu->addAction("Only whole words");
    searcherCtx.wholeWordsAct->setCheckable(true);

    searcherCtx.regexAct = searcherCtx.searchMenu->addAction("Use regular expression");
    searcherCtx.regexAct->setCheckable(true);

    textSearcher = std::make_unique<TextSearcher>(searcherCtx);

    auto highlightFoundTextSlot = [this]() { textSearcher->highlighAllFoundText(); };

    textSearcher->setEditor(handleTabs->getCurrentEditor());
    textFormatter->setEditor(handleTabs->getCurrentEditor());
    textColor->setEditor(handleTabs->getCurrentEditor());

    // getting the zoom value at startup
    textFormatter->setZoom(JSON::getValueFromSetting("zoom").toInt());

    connect(searcherCtx.caseSensitiveAct, &QAction::toggled, this, highlightFoundTextSlot);
    connect(searcherCtx.wholeWordsAct, &QAction::toggled, this, highlightFoundTextSlot);
    connect(searcherCtx.regexAct, &QAction::toggled, this, highlightFoundTextSlot);
    //-----------------------------------------------------------

    // search
    connect(ui->lineEditSearch, &QLineEdit::returnPressed, ui->btnFindNextSearch, &QPushButton::click);
    connect(ui->lineEditSearch, &QLineEdit::textChanged, this, highlightFoundTextSlot);
    connect(textEdit, &QTextEdit::textChanged, this, highlightFoundTextSlot);

    // btns styles
    QTextEdit* editor = handleTabs->getCurrentEditor();

    connect(handleTabs.get(), &HandleTabs::editorCreated, this, [this](QTextEdit *editor) {

        handleTabs->getCurrentEditor()->installEventFilter(this);
        handleTabs->getCurrentEditor()->viewport()->installEventFilter(this);

        auto updateButtons = [this](const QTextCharFormat& fmt) {
            ui->btnBold->setChecked(textFormatter->isBold(fmt));
            ui->btnItalic->setChecked(textFormatter->isItalic(fmt));
            ui->btnUnderline->setChecked(textFormatter->isUnderline(fmt));
            ui->btnStrikeOut->setChecked(textFormatter->isStrikeOut(fmt));
        };

        connect(editor, &QTextEdit::currentCharFormatChanged, this, updateButtons);
        connect(editor, &QTextEdit::selectionChanged, this, [editor, updateButtons]() {
            QTextCursor cursor = editor->textCursor();
            if (cursor.hasSelection()) {
                cursor.setPosition(cursor.selectionStart() + 1);
            }
            updateButtons(cursor.charFormat());
        });
    });


    ui->btnSettingSearch->setMenu(searcherCtx.searchMenu);
    ui->lineEditSearch->installEventFilter(this);

    // hotkey managment
    //==================
    // search & replace
    //==================
    QShortcut* exitFromSearch = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(exitFromSearch, &QShortcut::activated, this, [this]() {
        ui->searchWidget->hide();
        textSearcher->clearExtraSelection(); });
    //==================
    // zoom
    //==================
    auto updateZoom = [this](int delta) {
        if (delta > 0) textFormatter->zoomIn(delta);
        else if (delta < 0) textFormatter->zoomOut(-delta);
        else textFormatter->zoomReset();

        JSON::saveDataToSetting("zoom", textFormatter->getCurrentZoomValue());
        infoBar->setZoom(textFormatter->getCurrentZoomValue());
    };

    QShortcut* zoomInShortCutOne = new QShortcut(QKeySequence::ZoomIn, this);
    QShortcut* zoomInShortCutTwo = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Equal), this);
    connect(zoomInShortCutOne, &QShortcut::activated, this, [updateZoom]() {
            updateZoom(2);
    });
    connect(zoomInShortCutTwo, &QShortcut::activated, this, [updateZoom]() {
            updateZoom(2);
    });

    QShortcut* zoomOutShortCut = new QShortcut(QKeySequence::ZoomOut, this);
    connect(zoomOutShortCut, &QShortcut::activated, this, [updateZoom]() {
            updateZoom(-2);
    });

    QShortcut* zoomResetShortCut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_0), this);
    connect(zoomResetShortCut, &QShortcut::activated, this, [updateZoom]() {
            updateZoom(0);
    });

    //==================
    // tabs
    //==================
    connect(ui->tabWidget, &QTabWidget::currentChanged, this, [this](int index) {
        bool hasTabs = (ui->tabWidget->count() > 0);
        ui->fontStyleComboBox->setEnabled(hasTabs);

        if (!hasTabs) {
            QSignalBlocker blocker(ui->fontStyleComboBox);
            ui->fontStyleComboBox->setCurrentIndex(-1);
            ui->toolBar->hide();
            ui->fontWidget->hide();
            ui->actionFontIcon->setDisabled(true);
            ui->actionFontIcon->setChecked(false);
            ui->searchWidget->hide();
            ui->replaceWidget->hide();

        } else {
            ui->toolBar->show();
            ui->actionFontIcon->setEnabled(true);
        }

    });

    //==================
    // font
    //==================
    connect(ui->fontComboBox, &QFontComboBox::currentFontChanged, this, [this](const QFont& font){
        textFormatter->setFontFamily(font.family());
    });
    connect(textEdit, &QTextEdit::selectionChanged,
            this, &MainWindow::updateFontFamilyDisplay);
    connect(textEdit, &QTextEdit::cursorPositionChanged,
            this, &MainWindow::updateFontFamilyDisplay);

    //==================
    // link
    //==================
    textEdit->viewport()->setMouseTracking(true);
    textEdit->viewport()->installEventFilter(this);

    //==================
    // show html and md
    //==================
    connect(ui->actionmarkdown_code, &QAction::toggled,
            this, &MainWindow::onTogleMarkdownView);

    connect(ui->actionhtml_code, &QAction::toggled, this, [this](bool checked) {
        QTextEdit* editor = handleTabs->getCurrentEditor();

        if (!editor) {
            QSignalBlocker blocker(ui->actionhtml_code);
            ui->actionhtml_code->setChecked(false);
            Alerts::critical("Show html code", "Cannot toggle html code when no tabs are open!");
            return;
        }

        // check html file is open?
        QString content = checked ? editor->toHtml() : editor->toPlainText();

        if (checked) {
            QString rawHtml = editor->property("originalHtml").toString();

            if (rawHtml.isEmpty()) {
                rawHtml = editor->toHtml();
            }
            editor->setPlainText(rawHtml);
        } else {
            QString editedHtml = editor->toPlainText();
            editor->setProperty("originalHtml", editedHtml);
            editor->setHtml(editedHtml);
        }

        ui->toolBar->setEnabled(!checked);
        ui->fontWidget->setEnabled(!checked);
        ui->actionFontIcon->setEnabled(!checked);
        ui->actionmarkdown_code->setEnabled(!checked);

    });

    //==================
    // line break
    //==================
    connect(ui->actionLine_break, &QAction::toggled, this, [this](bool checked) {
        QTextEdit* editor = handleTabs->getCurrentEditor();

        if (!editor) {
            QSignalBlocker blocker(ui->actionLine_break);
            ui->actionLine_break->setChecked(false);
            Alerts::critical("Line break", "Cannot toggle word wrap when no tabs are open!");
            return;
        }

        handleTabs->getCurrentEditor()->setLineWrapMode(checked ? QTextEdit::WidgetWidth : QTextEdit::NoWrap);
    });

}

MainWindow::~MainWindow()
{
    delete ui;
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event) {

    // path
    if (watched == ui->pathLabel && event->type() == QEvent::MouseButtonPress) {
        QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);

        if (mouseEvent->button() == Qt::LeftButton) {
            fs->openInFileExplorer(fs->getFullPath(handleTabs->getIndexCurrentTab()));
            return true;
        }
    }

    // zoom
    QTextEdit* editor = handleTabs->getCurrentEditor();
    if (editor && watched == editor->viewport() && event->type() == QEvent::Wheel) {
        QWheelEvent* wheelEvent = static_cast<QWheelEvent*>(event);

        if (wheelEvent->modifiers() & Qt::ControlModifier) {
            if (wheelEvent->angleDelta().y() > 0) {
                textFormatter->zoomIn(1);
                JSON::saveDataToSetting("zoom", textFormatter->getCurrentZoomValue());
            } else if (wheelEvent->angleDelta().y() < 0) {
                textFormatter->zoomOut(1);
                JSON::saveDataToSetting("zoom", textFormatter->getCurrentZoomValue());
            }

            wheelEvent->accept();
            return true;
        }
    }

    // link
    QWidget *viewport = qobject_cast<QWidget*>(watched);
    QTextEdit *editorLink = viewport ? qobject_cast<QTextEdit*>(viewport->parentWidget()) : nullptr;

    if (editorLink) {
        if (event->type() == QEvent::MouseMove) {
            auto *mouseEvent = static_cast<QMouseEvent*>(event);
            QString anchor = editorLink->anchorAt(mouseEvent->pos());

            if (!anchor.isEmpty()) {
                editorLink->viewport()->setCursor(Qt::PointingHandCursor);
            } else {
                editorLink->viewport()->setCursor(Qt::IBeamCursor);
            }
        } else if (event->type() == QEvent::MouseButtonRelease) {
            auto *mouseEvent = static_cast<QMouseEvent*>(event);

            if (mouseEvent->button() == Qt::LeftButton &&
                (mouseEvent->modifiers() & Qt::ControlModifier)) {
                QString anchor = editorLink->anchorAt(mouseEvent->pos());

                if (!anchor.isEmpty()) {
                    bool isRedirect = Alerts::questYesOrNo("Open Link", "This may lead to an unsafe location. Hyperlinks can be harmful to your "
                                                      "computer and data. To protect your computer, click only those hyperlinks "
                                                      "from trusted sources.\n\n" + anchor);
                    if (isRedirect) {
                        QDesktopServices::openUrl(QUrl::fromUserInput(anchor));
                        return true;
                    }

                }
            }
        }
    }

    return QMainWindow::eventFilter(watched, event);
}

bool MainWindow::keyPressEvent(QObject *watched, QKeyEvent *event) {
    if ((watched == ui->lineEditSearch || watched == textEdit) && event->type() == QEvent::KeyPress) {
        QKeyEvent *keyEvent = static_cast<QKeyEvent*>(event);

        // for clear heading after Enter
        if (keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter) {
            if (textEdit->textCursor().blockFormat().headingLevel() > 0) {
                QTimer::singleShot(0, this, [this]() { textFormatter->toMainText(); });
            }
        }
    }

    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::updateFontFamilyDisplay() {
    QTextCharFormat fmt = handleTabs->getCurrentEditor()->textCursor().charFormat();
    QStringList families = fmt.fontFamilies().toStringList();
    QString family;

    if (!families.isEmpty()) {
        family = families.first();
    } else {
        family = fmt.font().family();
    }

    if (!ui->fontComboBox->isHidden()) {
        QSignalBlocker blocker(ui->fontComboBox);
        ui->fontComboBox->setCurrentFont(QFont(family));
    }
}

//==========================================================
//                          Tool Bar
//==========================================================
void MainWindow::onTogleMarkdownView(bool showRawCode) {
    QTextEdit* editor = handleTabs->getCurrentEditor();
    if (!editor) {
        QSignalBlocker blocker(ui->actionmarkdown_code);
        ui->actionmarkdown_code->setChecked(false);
        return;
    }

    QString rawMarkdown = showRawCode ? fs->toMarkdownWithFormatting(editor->document()) : editor->toPlainText();

    editor->clear();
    editor->setCurrentCharFormat(QTextCharFormat());

    fs->setRawMode(showRawCode);
    ui->toolBar->setEnabled(!showRawCode);
    ui->fontWidget->setEnabled(!showRawCode);
    ui->actionFontIcon->setEnabled(!showRawCode);
    ui->actionhtml_code->setEnabled(!showRawCode);

    if (showRawCode) {
        editor->setPlainText(rawMarkdown);
    } else {
        editor->setMarkdown(rawMarkdown);
    }
}


void MainWindow::on_actionTooldBar_triggered(bool checked)
{
    if (checked) ui->toolBar->hide();
    else ui->toolBar->show();
}


// Status Bar
void MainWindow::on_actionStatusBarHide_triggered(bool checked)
{
    if (checked) ui->statusBar->hide();
    else ui->statusBar->show();
}

// color
// change color
void MainWindow::on_actionchangeColorText_triggered()
{
    if (!handleTabs->getCurrentEditor()) return;

    QColor color = QColorDialog::getColor(Qt::white, this, "Choose color");
    textColor->changeColor(color);
}
// highlight
void MainWindow::on_actionchangeHighligtColor_triggered()
{
    if (!handleTabs->getCurrentEditor()) return;

    QColor color = QColorDialog::getColor(Qt::white, this, "Choose color");
    textColor->changeHighligher(color);
}

// font
void MainWindow::on_actionReset_text_settings_triggered()
{
    auto* editor = handleTabs->getCurrentEditor();
    auto defaultFont = QApplication::font();
    auto cursor = editor->textCursor();

    const bool resetWholeDoc = !cursor.hasSelection();

    if (resetWholeDoc) {
        if (!Alerts::questYesOrNo("Reset full text formatting",
                                 "Are you sure you want to reset all text formatting?")) {
            return;
        }
        cursor.select(QTextCursor::Document);
    }

    if (!editor) return;

    {
        const QSignalBlocker blockFont(ui->fontComboBox);
        const QSignalBlocker blockStyle(ui->fontStyleComboBox);

        ui->fontComboBox->setCurrentFont(defaultFont);
        ui->fontStyleComboBox->setCurrentIndex(0);
    }

    ui->actionmarkdown_code->setChecked(false);
    ui->actionhtml_code->setChecked(false);

    QTextCharFormat cleanFmt;
    cleanFmt.setFontFamilies({QApplication::font().family()});
    cleanFmt.setFontWeight(QFont::Normal);
    cleanFmt.setFontItalic(false);
    cleanFmt.setFontUnderline(false);
    cleanFmt.setFontStrikeOut(false);
    cleanFmt.setProperty(QTextFormat::FontSizeAdjustment, 0);
    cleanFmt.clearForeground();
    cleanFmt.clearBackground();

    cursor.setCharFormat(cleanFmt);

    QTextBlockFormat blockFmt;
    blockFmt.setAlignment(Qt::AlignLeft);
    blockFmt.setHeadingLevel(-1);
    cursor.setBlockFormat(blockFmt);

    if (resetWholeDoc) {
        cursor.clearSelection();
    }

    editor->setTextCursor(cursor);
    editor->setFocus();
}



//==========================================================
//                          Tabs
//==========================================================
void MainWindow::on_actionNew_Tab_triggered() {
    handleTabs->addNewTab();
}

void MainWindow::onTabCloseRequested(int index) {
    handleTabs->closeTab(index);
}

void MainWindow::on_actionClose_the_window_triggered() {
    handleTabs->closeCurrentTab();
}

void MainWindow::onTabChanged(int indexTab) {
    textEdit = handleTabs->getCurrentEditor();

    ui->pathLabel->setText(infoBar->getPath());

    textFormatter->setEditor(handleTabs->getCurrentEditor());
    textColor->setEditor(handleTabs->getCurrentEditor());
    textSearcher->setEditor(handleTabs->getCurrentEditor());

    QTextEdit* editor = handleTabs->getCurrentEditor();
    if (!editor) return;

    textFormatter->setZoom(JSON::getValueFromSetting("zoom").toInt());

    if (!editor->property("isSearchConnected").toBool()) {
        editor->setProperty("isSearchConnected", true);
        editor->installEventFilter(this);
        editor->viewport()->installEventFilter(this);

        connect(editor, &QTextEdit::textChanged, this, [this]() {
            textSearcher->highlighAllFoundText();
        });

    }

    if (ui->searchWidget->isVisible()) {
        textSearcher->highlighAllFoundText();
    } else {
        textSearcher->clearExtraSelection();
    }
}

void MainWindow::onTabMoved(int from, int to) {

}

//==========================================================
//                 Work With Application
//==========================================================
void MainWindow::on_actionNew_window_triggered() {
    QString programPath = QCoreApplication::applicationFilePath();

    QProcess::startDetached(programPath, QStringList());
}

void MainWindow::on_actionExit_triggered() {
    this->close();
}

//==========================================================
//                          File
//==========================================================
// Like "New File" but just creating a new tab
void MainWindow::on_actionNewFileIcon_triggered() {
    handleTabs->addNewTab();
}

void MainWindow::on_actionOpen_triggered() {
    fs->openFile();
    ui->pathLabel->setText(infoBar->getPath());
}
void MainWindow::on_actionOpenFileIcon_triggered() {
    on_actionOpen_triggered();
}

void MainWindow::on_actionSave_triggered() {
    fs->saveFile();
}
void MainWindow ::on_actionSaveFileIcon_triggered() {
    on_actionSave_triggered();
}


void MainWindow::on_actionSave_as_triggered() {
    fs->saveAsFile();
    ui->pathLabel->setText(infoBar->getPath());
}
void MainWindow::on_actionSaveAsFileIcon_triggered() {
    on_actionSave_as_triggered();
}


//==========================================================
//                          Work with text
//==========================================================
void MainWindow::on_actionCopy_triggered() {
    textEdit->copy();
}
void MainWindow::on_actionCopyTextIcon_triggered() {
    on_actionCopy_triggered();
}


void MainWindow::on_actionPaste_triggered() {
    textEdit->paste();
}
void MainWindow::on_actionPasteTextIcon_triggered() {
    on_actionPaste_triggered();
}


void MainWindow::on_actionCut_triggered() {
    textEdit->cut();
}
void MainWindow::on_actionCutTextIcon_triggered() {
    on_actionCut_triggered();
}


void MainWindow::on_actionUndo_triggered() {
    textEdit->undo();
}
void MainWindow::on_actionUndoIcon_triggered() {
    on_actionUndo_triggered();
}


void MainWindow::on_actionRedo_triggered() {
    textEdit->redo();
}
void MainWindow::on_actionRedoIcon_triggered() {
    on_actionRedo_triggered();
}


void MainWindow::on_actionSelect_all_triggered() {
    textEdit->selectAll();
}

void MainWindow::on_actionDelete_all_triggered() {
    QString textQuest = "Are you sure you want to clear the text without recovery?";

    if (Alerts::questYesOrNo("Delete All Text", textQuest))
        textEdit->clear();
}

//=========================================
//                  Search
//=========================================
void MainWindow::on_actionFind_triggered()
{
    if (ui->searchWidget->isHidden()) {
        ui->lineEditSearch->setFocus();
        ui->searchWidget->show();
        ui->replaceWidget->hide();
        return;
    }

    ui->searchWidget->hide();
    ui->replaceWidget->hide();
    textSearcher->clearExtraSelection();
}
void MainWindow::on_actionFindIcon_triggered()
{
    on_actionFind_triggered();
}

// Find
void MainWindow::on_btnFindNextSearch_clicked()
{
    textSearcher->findNext();
}
void MainWindow::on_actionFind_next_triggered()
{
    on_btnFindNextSearch_clicked();
}

void MainWindow::on_btnFindPreviousSearch_clicked()
{
    textSearcher->findPrevious();
}
void MainWindow::on_actionFind_earlier_triggered()
{
    on_btnFindPreviousSearch_clicked();
}


//=========================================
//                  Replace
//=========================================
void MainWindow::on_actionReplaceTextIcon_triggered()
{
    if (ui->replaceWidget->isHidden()) {
        ui->lineEditReplaceOn->setFocus();
        ui->searchWidget->show();
        ui->replaceWidget->show();
        return;
    }
    ui->searchWidget->hide();
    ui->replaceWidget->hide();
}

void MainWindow::on_btnReplaceNext_clicked()
{
    textSearcher->replaceNext(ui->lineEditSearch->text(), ui->lineEditReplaceOn->text());
}

void MainWindow::on_btnReplaceEverything_clicked()
{
    textSearcher->replaceAll(ui->lineEditSearch->text(), ui->lineEditReplaceOn->text());
}

void MainWindow::on_actionDate_and_time_triggered()
{
    textEdit->insertPlainText(Time::getCurrentDateAndTime());
}

//=========================================
//                  Zoom
//=========================================
void MainWindow::on_actionIncreseIcon_triggered()
{
    textFormatter->zoomIn(2);
    JSON::saveDataToSetting("zoom", textFormatter->getCurrentZoomValue());
}

void MainWindow::on_actionReduceIcon_triggered()
{
    textFormatter->zoomOut(2);
    JSON::saveDataToSetting("zoom", textFormatter->getCurrentZoomValue());
}

void MainWindow::on_actionZoom_reset_triggered()
{
    textFormatter->zoomReset();
    JSON::saveDataToSetting("zoom", textFormatter->getCurrentZoomValue());
}


//=========================================
//                  Styles
//=========================================
void MainWindow::on_btnBold_triggered()
{
    textFormatter->toggleBold();
}

void MainWindow::on_btnItalic_triggered()
{
    textFormatter->toggleItalic();
}

void MainWindow::on_btnUnderline_triggered()
{
    textFormatter->toggleUnderline();
}

void MainWindow::on_btnStrikeOut_triggered()
{
    textFormatter->toggleStrikeOut();
}

// Algnments
void MainWindow::on_actionAlignLeftIcon_triggered()
{
    textFormatter->alignLeft();
}

void MainWindow::on_actionAlignCenterIcon_triggered()
{
    textFormatter->alignCenter();
}


void MainWindow::on_actionAlignRightIcon_triggered()
{
    textFormatter->alignRight();
}

void MainWindow::on_actionAlignJustify_triggered()
{
    textFormatter->alignJustify();
}


// font
void MainWindow::on_actionFontIcon_triggered()
{
    if (ui->fontWidget->isHidden()) {
        ui->fontWidget->show();
        return;
    }

    ui->fontWidget->hide();
}

void MainWindow::on_fontStyleComboBox_currentIndexChanged(int index)
{

    switch (index) {
    case 0:
        textFormatter->toTitle();
        ui->fontStyleComboBox->setCurrentIndex(-1);
        break;
    case 1:
        textFormatter->toSubtitle();
        ui->fontStyleComboBox->setCurrentIndex(-1);
        break;
    case 2:
        textFormatter->toHeading();
        ui->fontStyleComboBox->setCurrentIndex(-1);
        break;
    case 3:
        textFormatter->toSubheading();
        ui->fontStyleComboBox->setCurrentIndex(-1);
        break;
    case 4:
        textFormatter->toSection();
        ui->fontStyleComboBox->setCurrentIndex(-1);
        break;
    case 5:
        textFormatter->toSubsection();
        ui->fontStyleComboBox->setCurrentIndex(-1);
        break;
    case 6:
        textFormatter->toMainText();
        ui->fontStyleComboBox->setCurrentIndex(-1);
        break;
    }
}


void MainWindow::on_actionAddLink_triggered()
{
    QTextEdit* editor = handleTabs->getCurrentEditor();
    if (!editor) {
        Log::error("Add Link: editor = nullptr");
        Alerts::critical("Add link", "editor = nullptr");
        return;
    }

    QTextCursor cursor = Cursor::expandFullLink(editor->textCursor());
    editor->setTextCursor(cursor);

    QString selectedText = cursor.selectedText().replace(QChar(0x2029), "\n");
    QString urlSelectedText = cursor.charFormat().anchorHref();

    AddLinkDialog* addLinkDialog = new AddLinkDialog(selectedText, urlSelectedText, this);
    addLinkDialog->setEditor(editor);
    addLinkDialog->open();
}



