#include "Ocr.h"

#include <QClipboard>
#include <QDesktopServices>
#include <QGuiApplication>
#include <QImageReader>
#include <QMimeData>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryFile>

#ifdef Q_OS_WIN
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Graphics.Imaging.h>
#include <winrt/Windows.Media.Ocr.h>
#include <winrt/Windows.Storage.Streams.h>

#include <QPointer>
#include <QThreadPool>

#include <cstring>
#endif

namespace {
constexpr int kGiveUpMs = 60'000;
constexpr int kBiggest = 4000;   // pixels a side: more is slow, and reads no better
}

Ocr::Ocr(QObject *parent) : QObject(parent) {
    m_waiting.setSingleShot(true);
    m_waiting.setInterval(kGiveUpMs);
    connect(&m_waiting, &QTimer::timeout, this, [this] { finish({}, {}); });
#ifdef Q_OS_WIN
    connect(QGuiApplication::clipboard(), &QClipboard::dataChanged, this, [this] {
        if (!m_waiting.isActive()) return;
        const QMimeData *data = QGuiApplication::clipboard()->mimeData();
        if (!data || !data->hasImage()) return;
        m_waiting.stop();
        read(QGuiApplication::clipboard()->image());
    });
#endif
}

bool Ocr::available() const {
#ifdef Q_OS_WIN
    return true;
#else
    return !QStandardPaths::findExecutable(QStringLiteral("tesseract")).isEmpty();
#endif
}

void Ocr::capture() {
    if (m_busy) return;
    m_busy = true;
    emit busyChanged();
#ifdef Q_OS_WIN
    // The Snipping Tool puts the region you select on the clipboard.
    QDesktopServices::openUrl(QUrl(QStringLiteral("ms-screenclip:")));
    m_waiting.start();
#else
    auto *file = new QTemporaryFile(QStringLiteral("lumo-XXXXXX.png"), this);
    if (!file->open()) {
        delete file;
        finish({}, tr("Couldn't take the picture."));
        return;
    }
    auto *p = new QProcess(this);
    connect(p, &QProcess::finished, this, [this, p, file] {
        const QImage image(file->fileName());
        p->deleteLater();
        file->deleteLater();
        if (image.isNull()) finish({}, {});   // cancelled
        else read(image);
    });
    connect(p, &QProcess::errorOccurred, this, [this, p, file](QProcess::ProcessError e) {
        if (e != QProcess::FailedToStart) return;
        p->deleteLater();
        file->deleteLater();
        finish({}, tr("Selecting a region needs Spectacle."));
    });
    p->start(QStringLiteral("spectacle"), {QStringLiteral("--region"), QStringLiteral("--background"), QStringLiteral("--nonotify"), QStringLiteral("--output"), file->fileName()});
#endif
}

void Ocr::readFile(const QUrl &file) {
    if (m_busy) return;
    m_busy = true;
    emit busyChanged();
    QImageReader reader(file.toLocalFile());
    reader.setAutoTransform(true);
    const QImage image = reader.read();
    if (image.isNull()) finish({}, tr("This file isn't a picture Lumo can read."));
    else read(image);
}

void Ocr::read(const QImage &picture) {
    QImage image = picture;
    if (image.width() > kBiggest || image.height() > kBiggest) image = image.scaled(kBiggest, kBiggest, Qt::KeepAspectRatio, Qt::SmoothTransformation);
#ifdef Q_OS_WIN
    image = image.convertToFormat(QImage::Format_RGBA8888_Premultiplied);
    QPointer<Ocr> self(this);
    QThreadPool::globalInstance()->start([self, image] {
        namespace wg = winrt::Windows::Graphics::Imaging;
        namespace wm = winrt::Windows::Media::Ocr;
        QString text, error;
        winrt::init_apartment();
        try {
            const wm::OcrEngine engine = wm::OcrEngine::TryCreateFromUserProfileLanguages();
            if (!engine) {
                error = tr("Windows has no text recognition for your languages. Add it in Windows' language settings.");
            } else {
                const uint32_t size = uint32_t(image.sizeInBytes());
                winrt::Windows::Storage::Streams::Buffer buffer(size);
                std::memcpy(buffer.data(), image.constBits(), size);
                buffer.Length(size);
                const auto bitmap = wg::SoftwareBitmap::CreateCopyFromBuffer(buffer, wg::BitmapPixelFormat::Rgba8, image.width(), image.height(),
                                                                             wg::BitmapAlphaMode::Premultiplied);
                QStringList lines;
                for (const auto &line : engine.RecognizeAsync(bitmap).get().Lines()) lines << QString::fromWCharArray(line.Text().c_str());
                text = lines.join(u'\n');
            }
        } catch (const winrt::hresult_error &e) {
            error = QString::fromWCharArray(e.message().c_str());
        }
        winrt::uninit_apartment();
        if (self) QMetaObject::invokeMethod(self, [self, text, error] { if (self) self->finish(text, error); });
    });
#else
    auto *p = new QProcess(this);
    connect(p, &QProcess::finished, this, [this, p](int code) {
        const QString text = QString::fromUtf8(p->readAllStandardOutput()).trimmed();
        p->deleteLater();
        finish(text, code == 0 ? QString() : QString::fromUtf8(p->readAllStandardError()).simplified().left(160));
    });
    connect(p, &QProcess::errorOccurred, this, [this, p](QProcess::ProcessError e) {
        if (e != QProcess::FailedToStart) return;
        p->deleteLater();
        finish({}, tr("Reading text in pictures needs tesseract."));
    });
    // Every language it has: better than guessing one.
    QProcess list;
    list.start(QStringLiteral("tesseract"), {QStringLiteral("--list-langs")});
    QStringList languages;
    if (list.waitForFinished(2000))
        for (const QString &l : QString::fromUtf8(list.readAllStandardOutput()).split(u'\n', Qt::SkipEmptyParts))
            if (!l.contains(u' ') && !l.contains(u'/') && l.trimmed() != QLatin1String("osd")) languages << l.trimmed();
    p->start(QStringLiteral("tesseract"), {QStringLiteral("stdin"), QStringLiteral("stdout"), QStringLiteral("-l"),
                                           languages.isEmpty() ? QStringLiteral("eng") : languages.mid(0, 4).join(u'+')});
    image.save(p, "PNG");
    p->closeWriteChannel();
#endif
}

void Ocr::finish(const QString &text, const QString &error) {
    m_busy = false;
    emit busyChanged();
    if (!text.trimmed().isEmpty()) QGuiApplication::clipboard()->setText(text.trimmed());
    emit done(text.trimmed(), error);
}
