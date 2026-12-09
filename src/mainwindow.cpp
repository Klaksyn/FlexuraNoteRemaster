#include <QWidget>
#include <QLabel>
#include <QProcess>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QKeySequence>
#include <QStatusBar>
#include <QTabBar>
#include <QRegularExpression>

#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "qfiledialog.h"

#include "json/json.h"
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

    ui->tabWidget->setTabsClosable(true);

    handleTabs = std::make_unique<HandleTabs>(ui->tabWidget, &infoBar);
    fs = std::make_unique<FS>(this, handleTabs.get(), ui->textEdit, &infoBar);

    Alerts::setDefaultParent(this);

    connect(ui->tabWidget, &QTabWidget::tabCloseRequested, this, &MainWindow::onTabCloseRequested);
    // Checking the tab change
    connect(ui->tabWidget, &QTabWidget::currentChanged, this, &MainWindow::onTabChanged);
    // Checking the movement of tabs
    connect(ui->tabWidget->tabBar(), &QTabBar::tabMoved, this, &MainWindow::onTabMoved);

    // setting find / replace text edit
    ui->searchWidget->hide();
    ui->replaceWidget->hide();

    // path event
    ui->pathLabel->installEventFilter(this);
    ui->pathLabel->setCursor(Qt::PointingHandCursor);

    // setting status bar
    ui->statusBar->addPermanentWidget(ui->pathLabel, 1);

    //-----------------------------------------------------------
    // search menu
    //-----------------------------------------------------------
    TextSearchContext searchCtx;
    searchCtx.searchWidget = ui->searchWidget;
    searchCtx.searchMenu = new QMenu(this);
    searchCtx.lineEditSearch = ui->lineEditSearch;
    searchCtx.editor = handleTabs->getCurrentEditor();

    searchCtx.caseSensitiveAct = searchCtx.searchMenu->addAction("Case sensitive");
    searchCtx.caseSensitiveAct->setCheckable(true);

    searchCtx.wholeWordsAct = searchCtx.searchMenu->addAction("Only whole words");
    searchCtx.wholeWordsAct->setCheckable(true);

    searchCtx.regexAct = searchCtx.searchMenu->addAction("Use regular expression");
    searchCtx.regexAct->setCheckable(true);

    text = std::make_unique<Text>(ui->textEdit, searchCtx, ui->lineEditReplaceOn);
    auto highlightFoundTextSlot = [this]() { text->highlighAllFoundText(); };
    // getting the zoom value at startup
    text->setPointSizeZoom(JSON::getValueFromSetting("zoom").toInt());

    connect(searchCtx.caseSensitiveAct, &QAction::toggled, this, highlightFoundTextSlot);
    connect(searchCtx.wholeWordsAct, &QAction::toggled, this, highlightFoundTextSlot);
    connect(searchCtx.regexAct, &QAction::toggled, this, highlightFoundTextSlot);
    //-----------------------------------------------------------

    // search
    connect(ui->lineEditSearch, &QLineEdit::returnPressed, ui->btnFindNextSearch, &QPushButton::click);
    connect(ui->lineEditSearch, &QLineEdit::textChanged, this, highlightFoundTextSlot);
    connect(ui->textEdit, &QTextEdit::textChanged, this, highlightFoundTextSlot);

    // btns styles
    QTextEdit* editor = handleTabs->getCurrentEditor();

    connect(handleTabs.get(), &HandleTabs::editorCreated, this, [this](QTextEdit *editor) {
        auto updateButtons = [this](const QTextCharFormat& fmt) {
            ui->btnBold->setChecked(text->isBold(fmt));
            ui->btnItalic->setChecked(text->isItalic(fmt));
            ui->btnUnderline->setChecked(text->isUnderline(fmt));
            ui->btnStrikeOut->setChecked(text->isStrikeOut(fmt));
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


    ui->btnSettingSearch->setMenu(searchCtx.searchMenu);
    ui->textEdit->installEventFilter(this);
    ui->textEdit->viewport()->installEventFilter(this);
    ui->lineEditSearch->installEventFilter(this);

    // hotkey managment
    //==================
    // search & replace
    //==================
    QShortcut* exitFromSearch = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(exitFromSearch, &QShortcut::activated, this, [this]() { ui->searchWidget->hide(); });
    //==================
    // zoom
    //==================
    QShortcut* zoomInShortCutOne = new QShortcut(QKeySequence::ZoomIn, this);
    QShortcut* zoomInShortCutTwo = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Equal), this);
    connect(zoomInShortCutOne, &QShortcut::activated, this, [this]() { text->zoomIn(2);
            JSON::saveDataToSetting("zoom", text->getCurrentZoomValue());    });
    connect(zoomInShortCutTwo, &QShortcut::activated, this, [this]() { text->zoomIn(2);
            JSON::saveDataToSetting("zoom", text->getCurrentZoomValue());    });

    QShortcut* zoomOutShortCut = new QShortcut(QKeySequence::ZoomOut, this);
    connect(zoomOutShortCut, &QShortcut::activated, this, [this]() { text->zoomOut(2);
            JSON::saveDataToSetting("zoom", text->getCurrentZoomValue());    });

    QShortcut* zoomResetShortCut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_0), this);
    connect(zoomResetShortCut, &QShortcut::activated, this, [this]() { text->zoomReset();
            JSON::saveDataToSetting("zoom", text->getCurrentZoomValue());    });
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
                text->zoomIn(1);
                JSON::saveDataToSetting("zoom", text->getCurrentZoomValue());
            } else if (wheelEvent->angleDelta().y() < 0) {
                text->zoomOut(1);
                JSON::saveDataToSetting("zoom", text->getCurrentZoomValue());
            }

            wheelEvent->accept();
            return true;
        }
    }

    return QMainWindow::eventFilter(watched, event);
}

bool MainWindow::keyPressEvent(QObject *watched, QKeyEvent *event) {
    if ((watched == ui->lineEditSearch || watched == ui->textEdit) && event->type() == QEvent::KeyPress) {
        QKeyEvent *keyEvent = static_cast<QKeyEvent*>(event);


        // for keys
    }

    return QMainWindow::eventFilter(watched, event);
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
    infoBar.setCurrentTab(indexTab);
    ui->pathLabel->setText(infoBar.getCurrentTabPath());

    QTextEdit* editor = handleTabs->getCurrentEditor();
    if (!editor) return;

    text->setEditor(editor);
    text->setPointSizeZoom(JSON::getValueFromSetting("zoom").toInt());

    if (!editor->property("isSearchConnected").toBool()) {
        editor->setProperty("isSearchConnected", true);
        editor->installEventFilter(this);
        editor->viewport()->installEventFilter(this);

        connect(editor, &QTextEdit::textChanged, this, [this]() {
            text->highlighAllFoundText();
        });

    }

    if (ui->searchWidget->isVisible()) {
        text->highlighAllFoundText();
    } else {
        text->clearExtraSelection();
    }
}

void MainWindow::onTabMoved(int from, int to) {
    infoBar.changeIndexTab(from, to);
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
    ui->pathLabel->setText(infoBar.getCurrentTabPath());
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
    ui->pathLabel->setText(infoBar.getCurrentTabPath());
}
void MainWindow::on_actionSaveAsFileIcon_triggered() {
    on_actionSave_as_triggered();
}


//==========================================================
//                          Work with text
//==========================================================
void MainWindow::on_actionCopy_triggered() {
    text->copy();
}
void MainWindow::on_actionCopyTextIcon_triggered() {
    on_actionCopy_triggered();
}


void MainWindow::on_actionPaste_triggered() {
    text->paste();
}
void MainWindow::on_actionPasteTextIcon_triggered() {
    on_actionPaste_triggered();
}


void MainWindow::on_actionCut_triggered() {
    text->cut();
}
void MainWindow::on_actionCutTextIcon_triggered() {
    on_actionCut_triggered();
}


void MainWindow::on_actionUndo_triggered() {
    text->undo();
}
void MainWindow::on_actionUndoIcon_triggered() {
    on_actionUndo_triggered();
}


void MainWindow::on_actionRedo_triggered() {
    text->redo();
}
void MainWindow::on_actionRedoIcon_triggered() {
    on_actionRedo_triggered();
}


void MainWindow::on_actionSelect_all_triggered() {
    text->selectAll();
}

void MainWindow::on_actionDelete_all_triggered() {
    QString textQuest = "Are you sure you want to clear the text without recovery?";

    if (Alerts::questYesOrNo("Delete All Text", textQuest))
        text->deleteAll();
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
    text->clearExtraSelection();
}
void MainWindow::on_actionFindIcon_triggered()
{
    on_actionFind_triggered();
}

// Find
void MainWindow::on_btnFindNextSearch_clicked()
{
    text->findNext();
}
void MainWindow::on_actionFind_next_triggered()
{
    on_btnFindNextSearch_clicked();
}

void MainWindow::on_btnFindPreviousSearch_clicked()
{
    text->findPrevious();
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
    text->replaceNext(ui->lineEditSearch->text(), ui->lineEditReplaceOn->text());
}

void MainWindow::on_btnReplaceEverything_clicked()
{
    text->replaceAll(ui->lineEditSearch->text(), ui->lineEditReplaceOn->text());
}

void MainWindow::on_actionDate_and_time_triggered()
{
    ui->textEdit->insertPlainText(Time::getCurrentDateAndTime());
}

//=========================================
//                  Zoom
//=========================================
void MainWindow::on_actionIncreseIcon_triggered()
{
    text->zoomIn(2);
    JSON::saveDataToSetting("zoom", text->getCurrentZoomValue());
}

void MainWindow::on_actionReduceIcon_triggered()
{
    text->zoomOut(2);
    JSON::saveDataToSetting("zoom", text->getCurrentZoomValue());
}

void MainWindow::on_actionZoom_reset_triggered()
{
    text->zoomReset();
    JSON::saveDataToSetting("zoom", text->getCurrentZoomValue());
}


//=========================================
//                  Styles
//=========================================
void MainWindow::on_btnBold_triggered()
{
    text->toggleBold();
}

void MainWindow::on_btnItalic_triggered()
{
    text->toggleItalic();
}

void MainWindow::on_btnUnderline_triggered()
{
    text->toggleUnderline();
}

void MainWindow::on_btnStrikeOut_triggered()
{
    text->toggleStrikeOut();
}

// Algnments
void MainWindow::on_actionAlignLeftIcon_triggered()
{
    text->alignLeft();
}

void MainWindow::on_actionAlignCenterIcon_triggered()
{
    text->alignCenter();
}


void MainWindow::on_actionAlignRightIcon_triggered()
{
    text->alignRight();
}





