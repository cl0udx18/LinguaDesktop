#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProcess>
#include <QProgressDialog>
#include <QRegularExpressionValidator>
#include <QSaveFile>

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("Lingua Desktop");
    const auto profile = QDir::homePath() + "/.local/share/lingua-desktop";
    const auto path = profile + "/api";
    if (!QDir().mkpath(profile)) {
        QMessageBox::critical(nullptr, "Lingua Desktop", "Cannot create the profile directory.");
        return 1;
    }
    if (!QFile::exists(path)) {
        QDialog dialog;
        QFormLayout layout(&dialog);
        QLabel info("Unofficial client using the Telegram API. Register an app at "
                    "<a href=\"https://my.telegram.org\">my.telegram.org</a>.<br>"
                    "Your API credentials will be saved locally in your private profile.<br>"
                    "Setup downloads two Argos models (about 238 MB).");
        info.setOpenExternalLinks(true);
        layout.addRow(&info);
        QLineEdit id, hash;
        id.setValidator(new QRegularExpressionValidator(QRegularExpression("[1-9][0-9]{0,9}"), &id));
        hash.setEchoMode(QLineEdit::Password);
        hash.setValidator(new QRegularExpressionValidator(QRegularExpression("[a-fA-F0-9]{32}"), &hash));
        layout.addRow("API &ID", &id);
        layout.addRow("API &hash", &hash);
        QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        layout.addRow(&buttons);
        QObject::connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        QObject::connect(&buttons, &QDialogButtonBox::accepted, &dialog, [&] {
            if (id.hasAcceptableInput() && id.text().toInt() > 0 && hash.hasAcceptableInput()) {
                dialog.accept();
            } else {
                QMessageBox::warning(&dialog, "Check credentials", "Enter a numeric API ID and a 32-character hexadecimal hash.");
            }
        });
        if (dialog.exec() != QDialog::Accepted) return 1;
        QSaveFile file(path);
        const auto data = (id.text() + " " + hash.text() + "\n").toLatin1();
        if (!file.open(QIODevice::WriteOnly)
            || !file.setPermissions(QFile::ReadOwner | QFile::WriteOwner)
            || file.write(data) != data.size() || !file.commit()) {
            QMessageBox::critical(nullptr, "Lingua Desktop", "Could not save the API credentials.");
            return 1;
        }
    }
    const auto dir = QCoreApplication::applicationDirPath();
    QProgressDialog progress("Preparing offline translation…", "Cancel", 0, 0);
    progress.setMinimumWidth(410);
    QProcess worker;
    QObject::connect(&worker, &QProcess::readyReadStandardOutput, [&] {
        progress.setLabelText(QString::fromUtf8(worker.readAllStandardOutput()).trimmed());
    });
    QObject::connect(&worker, &QProcess::finished, &progress, &QDialog::accept);
    QObject::connect(&worker, &QProcess::errorOccurred, &progress, &QDialog::reject);
    worker.start(dir + "/.venv/bin/python", {"-I", dir + "/download_models.py", profile + "/models"});
    if (progress.exec() != QDialog::Accepted && worker.state() != QProcess::NotRunning) {
        worker.kill();
        worker.waitForFinished();
        return 1;
    }
    if (worker.error() == QProcess::FailedToStart || worker.exitCode() != 0
        || worker.exitStatus() != QProcess::NormalExit) {
        QMessageBox::critical(nullptr, "Lingua Desktop",
            "Could not download or verify the Argos models. Check your internet connection and free disk space, then reopen Lingua.");
        return 1;
    }
}
