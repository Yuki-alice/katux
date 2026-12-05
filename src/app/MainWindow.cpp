#include "app/MainWindow.h"
#include "notes/MarkdownHighlighter.h"

#include <QAction>
#include <QCloseEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPdfDocument>
#include <QPdfPageNavigator>
#include <QPdfView>
#include <QPlainTextEdit>
#include <QSaveFile>
#include <QSplitter>
#include <QStatusBar>
#include <QTimer>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    m_doc = new QPdfDocument(this);

    m_pdfView = new QPdfView(this);
    m_pdfView->setDocument(m_doc);
    m_pdfView->setPageMode(QPdfView::PageMode::MultiPage);
    m_pdfView->setZoomMode(QPdfView::ZoomMode::FitToWidth);

    m_editor = new QPlainTextEdit(this);
    m_editor->setPlaceholderText(tr("打开一篇 PDF 后在这里写 Markdown 笔记……"));
    m_editor->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_editor->setEnabled(false);
    new MarkdownHighlighter(m_editor->document());

    m_splitter = new QSplitter(Qt::Horizontal, this);
    m_splitter->addWidget(m_pdfView);
    m_splitter->addWidget(m_editor);
    m_splitter->setStretchFactor(0, 3);
    m_splitter->setStretchFactor(1, 2);
    setCentralWidget(m_splitter);

    // Debounced autosave: write the note 800 ms after the last keystroke.
    m_autosave = new QTimer(this);
    m_autosave->setSingleShot(true);
    m_autosave->setInterval(800);
    connect(m_autosave, &QTimer::timeout, this, &MainWindow::saveNote);
    connect(m_editor, &QPlainTextEdit::textChanged, this, [this] {
        if (!m_notePath.isEmpty())
            m_autosave->start();
    });

    m_pageLabel = new QLabel(this);
    statusBar()->addPermanentWidget(m_pageLabel);
    connect(m_pdfView->pageNavigator(), &QPdfPageNavigator::currentPageChanged,
            this, &MainWindow::updateStatus);

    setupMenus();
    setWindowTitle(QStringLiteral("Katux"));
}

void MainWindow::setupMenus()
{
    QMenu *file = menuBar()->addMenu(tr("文件(&F)"));

    QAction *open = file->addAction(tr("打开 PDF…"), this, &MainWindow::openPdfDialog);
    open->setShortcut(QKeySequence::Open);

    QAction *save = file->addAction(tr("保存笔记"), this, &MainWindow::saveNote);
    save->setShortcut(QKeySequence::Save);

    file->addSeparator();
    QAction *quit = file->addAction(tr("退出"), this, &QWidget::close);
    quit->setShortcut(QKeySequence::Quit);
    quit->setMenuRole(QAction::QuitRole);

    QMenu *note = menuBar()->addMenu(tr("笔记(&N)"));
    QAction *ref = note->addAction(tr("插入当前页码引用"), this, &MainWindow::insertPageReference);
    ref->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_R));

    QMenu *view = menuBar()->addMenu(tr("视图(&V)"));
    QAction *toggleNote = view->addAction(tr("显示笔记栏"));
    toggleNote->setCheckable(true);
    toggleNote->setChecked(true);
    toggleNote->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Backslash));
    connect(toggleNote, &QAction::toggled, m_editor, &QWidget::setVisible);
}

void MainWindow::openPdfDialog()
{
    const QString path = QFileDialog::getOpenFileName(
        this, tr("打开 PDF"), QString(), tr("PDF 文件 (*.pdf)"));
    if (!path.isEmpty())
        openPdf(path);
}

bool MainWindow::openPdf(const QString &path)
{
    if (m_autosave->isActive()) {
        m_autosave->stop();
        saveNote();
    }

    const QPdfDocument::Error err = m_doc->load(path);
    if (err != QPdfDocument::Error::None) {
        QMessageBox::warning(this, tr("无法打开"), tr("无法打开 PDF：%1").arg(path));
        return false;
    }

    const QFileInfo fi(path);
    m_pdfPath = fi.absoluteFilePath();
    loadNote(fi.absolutePath() + QLatin1Char('/') + fi.completeBaseName() + QStringLiteral(".md"));

    setWindowTitle(QStringLiteral("%1 — Katux").arg(fi.fileName()));
    updateStatus();
    return true;
}

void MainWindow::loadNote(const QString &notePath)
{
    m_notePath.clear(); // suppress autosave while replacing text

    QString text;
    QFile f(notePath);
    if (f.open(QIODevice::ReadOnly | QIODevice::Text))
        text = QString::fromUtf8(f.readAll());
    else
        text = QStringLiteral("# %1\n\n").arg(QFileInfo(m_pdfPath).completeBaseName());

    m_editor->setPlainText(text);
    m_editor->setEnabled(true);
    m_notePath = notePath;
}

void MainWindow::saveNote()
{
    if (m_notePath.isEmpty())
        return;

    QSaveFile f(m_notePath); // atomic write
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        statusBar()->showMessage(tr("笔记保存失败：%1").arg(f.errorString()), 5000);
        return;
    }
    f.write(m_editor->toPlainText().toUtf8());
    if (f.commit())
        statusBar()->showMessage(tr("已保存 %1").arg(QFileInfo(m_notePath).fileName()), 1500);
}

void MainWindow::insertPageReference()
{
    if (m_pdfPath.isEmpty())
        return;
    const int page = m_pdfView->pageNavigator()->currentPage() + 1;
    m_editor->insertPlainText(QStringLiteral("[p.%1]").arg(page));
    m_editor->setFocus();
}

void MainWindow::updateStatus()
{
    if (m_doc->pageCount() <= 0) {
        m_pageLabel->clear();
        return;
    }
    m_pageLabel->setText(tr("第 %1 / %2 页")
                             .arg(m_pdfView->pageNavigator()->currentPage() + 1)
                             .arg(m_doc->pageCount()));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    m_autosave->stop();
    saveNote();
    event->accept();
}
