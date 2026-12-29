#pragma once

#include "tabs/handletabs.h"
#include "fs/fs.h"
#include "text/textsearcher.h"
#include "text/textformatter.h"
#include "text/textcolor.h"
#include "infobar/infobar.h"
#include "time/time.h"

#include <QMainWindow>
#include <QShortcut>
#include <QKeySequence>
#include <QTextEdit>
#include <QKeyEvent>
#include <QMenu>
#include <QEvent>
#include <memory>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void on_actionNew_Tab_triggered();

    void onTabCloseRequested(int index);
    void onTabChanged(int indexTab);
    void onTabMoved(int from, int to);
    void on_actionClose_the_window_triggered();

    void on_actionOpen_triggered();

    void on_actionNew_window_triggered();

    void on_actionSave_triggered();

    void on_actionSave_as_triggered();

    void on_actionOpenFileIcon_triggered();

    void on_actionSaveFileIcon_triggered();

    void on_actionSaveAsFileIcon_triggered();

    void on_actionNewFileIcon_triggered();

    void on_actionCopyTextIcon_triggered();

    void on_actionPasteTextIcon_triggered();

    void on_actionCutTextIcon_triggered();

    void on_actionCut_triggered();

    void on_actionCopy_triggered();

    void on_actionPaste_triggered();

    void on_actionExit_triggered();

    void on_actionUndoIcon_triggered();

    void on_actionUndo_triggered();

    void on_actionRedo_triggered();

    void on_actionRedoIcon_triggered();

    void on_actionSelect_all_triggered();

    void on_actionDelete_all_triggered();

    void on_actionFind_triggered();

    void on_actionFindIcon_triggered();

    void on_actionReplaceTextIcon_triggered();

    void on_btnFindNextSearch_clicked();

    void on_btnFindPreviousSearch_clicked();

    void on_actionIncreseIcon_triggered();

    void on_actionReduceIcon_triggered();

    void on_actionZoom_reset_triggered();

    void on_btnReplaceNext_clicked();

    void on_btnReplaceEverything_clicked();

    void on_btnBold_triggered();

    void on_btnItalic_triggered();

    void on_btnUnderline_triggered();

    void on_btnStrikeOut_triggered();

    void on_actionAlignLeftIcon_triggered();

    void on_actionAlignCenterIcon_triggered();

    void on_actionAlignRightIcon_triggered();

    void on_actionDate_and_time_triggered();

    void on_actionFind_next_triggered();

    void on_actionFind_earlier_triggered();

    void on_fontStyleComboBox_currentIndexChanged(int index);

    void on_actionAddLink_triggered();

    void on_actionFontIcon_triggered();


    void on_actionAlignJustify_triggered();


    void on_actionStatusBarHide_triggered(bool checked);

    void on_actionTooldBar_triggered(bool checked);

    void on_actionchangeColorText_triggered();

    void on_actionchangeHighligtColor_triggered();

    void on_actionReset_text_settings_triggered();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    bool keyPressEvent(QObject *watched, QKeyEvent *event);
    void onTogleMarkdownView(bool showRawCode);
    void onTogleHtmlView(bool showRawCode);
    void updateFontFamilyDisplay();

private:
    Ui::MainWindow *ui;
    QTextEdit* textEdit = nullptr;

    std::unique_ptr<HandleTabs> handleTabs;
    std::unique_ptr<FS> fs;
    std::unique_ptr<TextSearcher> textSearcher;
    std::unique_ptr<TextFormatter> textFormatter;
    std::unique_ptr<TextColor> textColor;

    std::unique_ptr<InfoBar> infoBar;


};

