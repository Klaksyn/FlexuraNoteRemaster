#pragma once

#include <QDialog>
#include <QTextEdit>

#include "ui_addlinkdialog.h"

namespace Ui {
class AddLinkDialog;
}

class AddLinkDialog : public QDialog, public Ui::AddLinkDialog
{
    Q_OBJECT

public:
    explicit AddLinkDialog(const QString &selectedText, const QString &urlSelectedText,
                           QWidget *parent = nullptr);
    ~AddLinkDialog();

    void setEditor(QTextEdit *textEdit);

private slots:
    void on_cancelButton_clicked();

    void on_InsertButton_clicked();

private:
    Ui::AddLinkDialog *ui;

    QTextEdit *m_textEdit = nullptr;

    bool isTextEditSet();
};

