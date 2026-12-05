#pragma once

#include <QMainWindow>

class QPdfDocument;
class QPdfView;
class QPlainTextEdit;
class QSplitter;
class QTimer;
class QLabel;

// M0 skeleton: PDF on the left, Markdown note on the right.
// The note for "paper.pdf" is stored next to it as "paper.md" and autosaved.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

    bool openPdf(const QString &path);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void setupMenus();
    void openPdfDialog();
    void loadNote(const QString &notePath);
    void saveNote();
    void insertPageReference();
    void updateStatus();

    QPdfDocument *m_doc = nullptr;
    QPdfView *m_pdfView = nullptr;
    QPlainTextEdit *m_editor = nullptr;
    QSplitter *m_splitter = nullptr;
    QTimer *m_autosave = nullptr;
    QLabel *m_pageLabel = nullptr;

    QString m_pdfPath;
    QString m_notePath;
};
