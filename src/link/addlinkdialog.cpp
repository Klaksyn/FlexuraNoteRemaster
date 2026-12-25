#include <QTextDocumentFragment>
#include <QTextCursor>

#include "addlinkdialog.h"
#include "ui_addlinkdialog.h"
#include "../log/log.h"
#include "../alerts/alerts.h"

AddLinkDialog::AddLinkDialog(const QString &selectedText, const QString &urlSelectedText, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::AddLinkDialog)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
    ui->lineEditText->setText(selectedText);
    ui->lineEditAddress->setText(urlSelectedText);

}

AddLinkDialog::~AddLinkDialog()
{
    delete ui;
}

void AddLinkDialog::setEditor(QTextEdit *textEdit) {
    m_textEdit = textEdit;
}

bool AddLinkDialog::isTextEditSet() {
    return m_textEdit != nullptr;
}

void AddLinkDialog::on_InsertButton_clicked()
{
    if (!isTextEditSet()) {
        Log::error("Text Edit is not set!");
        Alerts::critical("Add Link Dialog", "Text Edit is not set!");
        return;
    }

    QString url = ui->lineEditAddress->text();
    QString linkText = ui->lineEditText->text().isEmpty() ? "" : ui->lineEditText->text();
    QString markdown = QString("[%1](%2)").arg(linkText, url);

    if (url.isEmpty()) return;

    QTextDocumentFragment fragment = QTextDocumentFragment::fromMarkdown(markdown);
    QTextCursor cursor = m_textEdit->textCursor();
    cursor.insertFragment(fragment);

    cursor.setCharFormat(QTextCharFormat());
    m_textEdit->setTextCursor(cursor);

    accept();
}

void AddLinkDialog::on_cancelButton_clicked()
{
    reject();
}


