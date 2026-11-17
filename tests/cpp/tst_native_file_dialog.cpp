// SPDX-License-Identifier: LGPL-3.0-or-later
#include "file_dialog_adapter.h"
#include "native_file_dialog_backend.h"
#include <QApplication>
#include <QFileDialog>
#include <QTemporaryDir>
#include <QSignalSpy>
#include <QtTest>

using namespace QindaTK;
class TstNativeFileDialog final : public QObject {
    Q_OBJECT
private slots:
    void saveFileUrlSelectsParentAndSuggestedName()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        FileDialogAdapter adapter;
        adapter.setBackend(std::make_shared<NativeFileDialogBackend>());
        const auto path = directory.filePath(QStringLiteral("new-download.dat"));
        const auto id = adapter.request(QStringLiteral("save"), {}, QUrl::fromLocalFile(path));
        QFileDialog *dialog = nullptr;
        QTRY_VERIFY(([&] {
            for (auto *widget : QApplication::topLevelWidgets())
                if (auto *picker = qobject_cast<QFileDialog *>(widget); picker && picker->isVisible()) { dialog = picker; return true; }
            return false;
        })());
        QCOMPARE(dialog->directory().absolutePath(), directory.path());
        QCOMPARE(dialog->selectedFiles(), QStringList{path});
        QVERIFY(!QFile::exists(path));
        QVERIFY(adapter.cancel(id));
        QCOMPARE(adapter.pendingCount(), 0);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    }
    void nativeDialogCancellation()
    {
        FileDialogAdapter adapter;
        adapter.setBackend(std::make_shared<NativeFileDialogBackend>());
        QVERIFY(adapter.available());
        const QString id = adapter.request(QStringLiteral("open"));
        QVERIFY(!id.isEmpty());
        QCOMPARE(adapter.pendingCount(), 1);
        QSignalSpy finished(&adapter, &FileDialogAdapter::finished);
        QVERIFY(adapter.cancel(id));
        QCOMPARE(finished.size(), 1);
        QCOMPARE(finished.first().at(1).toMap().value(QStringLiteral("status")).toString(),
                 QStringLiteral("canceled"));
        QCOMPARE(adapter.pendingCount(), 0);
        QCoreApplication::processEvents();
        QCOMPARE(finished.size(), 1);
    }
};
QTEST_MAIN(TstNativeFileDialog)
#include "tst_native_file_dialog.moc"
