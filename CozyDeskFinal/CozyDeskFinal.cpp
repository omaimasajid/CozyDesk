#include "CozyDeskFinal.h"
#include "MusicPlayer.h"
#include "Pet.h"
#include "PomodoroTimer.h"
#include "Notes.h"
#include <QTime>
#include <Qlistwidget>
#include <QFileInfo>
#include <QFile>
#include <QDir>
#include <QCoreApplication>
#include <QWidget.h>
#include <qmessagebox.h>
#include <QPushButton>
#include <QEvent>
#include <QCursor>
#include <QIcon>
#include <QSize>
#include <QFileDialog>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QSystemTrayIcon>
#include <QStyle>
#include <QComboBox>
#include <QDebug>
#include <QHBoxLayout>
#include <QGraphicsDropShadowEffect>
#include <QColor>

namespace {
    QIcon loadIconAsset(const QString& relativePath)
    {
        const QStringList candidates = {
            QCoreApplication::applicationDirPath() + "/" + relativePath,
            QDir::currentPath() + "/" + relativePath,
            relativePath
        };

        for (const QString& path : candidates) {
            if (QFileInfo::exists(path)) {
                QIcon icon(path);
                if (!icon.pixmap(24, 24).isNull()) {
                    return icon;
                }
            }
        }

        qWarning() << "Could not load icon:" << relativePath;
        return QIcon();
    }
} // namespace

CozyDeskFinal::CozyDeskFinal(QWidget* parent)
    : QMainWindow(parent)
{
    ui.setupUi(this);

    applyShadow(ui.musicFrame);
    applyShadow(ui.notesFrame);
    applyShadow(ui.timerFrame);
    applyShadow(ui.todolistFrame);
    applyShadow(ui.Dwidget);
    applyShadow(ui.Rwidget);


    setMinimumSize(0, 0);
    setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
    resize(1200, 800);
    // this is for the fancy style
    QFile file("style.qss");
    if (file.open(QFile::ReadOnly)) {
        setStyleSheet(QString::fromUtf8(file.readAll()));
    }


    // background

    QPalette palette;
    palette.setBrush(QPalette::Window, QPixmap("petsprites/bg.jpeg").scaled(size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    setPalette(palette);



    //stuff for the buttons & icons (24x24 in petsprites/)
    ui.btnBold->setText("B");

    const QSize iconSize(24, 24);

    ui.btnNewNote->setIcon(loadIconAsset("petsprites/plus.png"));
    ui.btnNewNote->setIconSize(iconSize);
    ui.btnNewNote->setText("");

    ui.btnHeading->setIcon(loadIconAsset("petsprites/letter-h.png"));
    ui.btnHeading->setIconSize(iconSize);
    ui.btnHeading->setText("");

    ui.btnBullet->setIcon(loadIconAsset("petsprites/list.png"));
    ui.btnBullet->setIconSize(iconSize);
    ui.btnBullet->setText("");

    ui.btnSave->setIcon(loadIconAsset("petsprites/save.png"));
    ui.btnSave->setIconSize(iconSize);
    ui.btnSave->setText("");

    ui.btnDeleteNote->setIcon(loadIconAsset("petsprites/trash.png"));
    ui.btnDeleteNote->setIconSize(iconSize);
    ui.btnDeleteNote->setText("");

    // Timer icons (24x24 in petsprites/)
    ui.startTime->setIcon(loadIconAsset("petsprites/play.png"));
    ui.startTime->setIconSize(iconSize);
    ui.startTime->setText("");

    ui.pauseTime->setIcon(loadIconAsset("petsprites/pause.png"));
    ui.pauseTime->setIconSize(iconSize);
    ui.pauseTime->setText("");

    ui.resetTime->setIcon(loadIconAsset("petsprites/rotate-ccw.png"));
    ui.resetTime->setIconSize(iconSize);
    ui.resetTime->setText("");

    // To-do list icons (24x24 in petsprites/)
    ui.addTask->setIcon(loadIconAsset("petsprites/plus.png"));
    ui.addTask->setIconSize(iconSize);
    ui.addTask->setText("");

    ui.delTask->setIcon(loadIconAsset("petsprites/trash.png"));
    ui.delTask->setIconSize(iconSize);
    ui.delTask->setText("");


    //music player stuffs

    MP = new MusicPlayer(this);
    ui.volSlider->hide();
    ui.playButton->setText("▶");


    // user does smt > code reacts

    connect(ui.fileButton, &QPushButton::clicked, this, [this]() {
        QStringList files = QFileDialog::getOpenFileNames(this, "Select a song", "",
            "Audio Files (*.mp3 *.wav *.flac *.ogg)");
        MP->loadfiles(files);
        ui.songDropdown->blockSignals(true);
        ui.songDropdown->clear();
        for (QString file : files) {
            QFileInfo info(file);
            ui.songDropdown->addItem(info.fileName());
        }
        ui.songDropdown->blockSignals(false);
        });

    connect(ui.songDropdown, &QComboBox::currentIndexChanged, this, [this](int i) {
        MP->playSongAt(i);
        });

    connect(ui.playButton, &QPushButton::clicked, this, [this]() {
        if (ui.playButton->text() == "▶") {
            if (!MP->hasSongs()) {
                QMessageBox msg(NULL);
                msg.setWindowTitle("CozyDesk");
                msg.setText("No song added to play.");
                msg.setInformativeText("Add a song from your files first.");
                QIcon icon(":/CozyDeskFinal/sad.png");
                msg.setIconPixmap(icon.pixmap(QSize(50, 50)));
                msg.exec();
                return;
            }
            ui.playButton->setText("II");
            MP->playSong();
        }
        else {
            ui.playButton->setText("▶");
            MP->pauseSong();
        }
        });

    connect(ui.nextButton, &QPushButton::clicked, this, [this]() {
        MP->nextSong();
        });
    connect(ui.prevButton, &QPushButton::clicked, this, [this]() {
        MP->prevSong();
        });

    connect(ui.volButton, &QPushButton::clicked, this, [this]() {
        ui.volSlider->setVisible(!ui.volSlider->isVisible());
        });

    connect(ui.volSlider, &QSlider::sliderMoved, this, [this](int v) {
        MP->setVolume(v);
        });

    connect(ui.playerSlider, &QSlider::sliderMoved, this, [this](int v) {
        MP->setMusicSlider(v);
        });

    connect(MP, &MusicPlayer::positionChange, this, [this](qint64 p) {
        ui.playerSlider->blockSignals(true);
        ui.playerSlider->setValue(p * 1000 / MP->getDuration());
        ui.playerSlider->blockSignals(false);
        });

    connect(MP, &MusicPlayer::durationChange, this, [this](qint64 d) {
        ui.playerSlider->setMaximum(1000);
        });


    // song changes > update the dropdown menu > dont trigger extra plays
    connect(MP, &MusicPlayer::songChange, this, [this](QString n) {
        ui.songDropdown->blockSignals(true);
        ui.songDropdown->setCurrentIndex(MP->getSongIndex());
        ui.songDropdown->blockSignals(false);
        });


    connect(ui.repeatButton, &QPushButton::clicked, this, [this]() {
        //for music player
        MP->toggleRepeat();
        //for button color
        repeatOn = !repeatOn;
        if (repeatOn) {
            ui.repeatButton->setStyleSheet(
                "QPushButton { background-color: none; border-radius: none; border: none; font-size: 20px; font-weight: bold; color: #5883A7; }"
                "QPushButton:hover { background-color: none; color: #486D9C; }"
                "QPushButton:pressed { background-color: none; color: black; }"
            );
        }
        else {
            ui.repeatButton->setStyleSheet(
                "QPushButton { background-color: none; border-radius: none; border: none; font-size: 20px; font-weight: bold; color: #173357; }"
                "QPushButton:hover { background-color: none; color: #486D9C; }"
                "QPushButton:pressed { background-color: none; color: black; }"
            );
        }
        });

    // Below this is the stuff for the pet

    pet = new petwidget(ui.petFrame);
    pet->setGeometry(0, 0, ui.petFrame->width(), ui.petFrame->height());

    connect(MP, &MusicPlayer::isplaying, pet, &petwidget::isPetListening);


    // timer stuffs

    alarmPlayer = new QMediaPlayer(this);
    alarmOutput = new QAudioOutput(this);
    alarmPlayer->setAudioOutput(alarmOutput);

    PT = new PomodoroTimer(this);
    notif = new QSystemTrayIcon(this);
    notif->setIcon(style()->standardIcon(QStyle::SP_MessageBoxInformation));
    notif->show();

    connect(ui.startTime, &QPushButton::clicked, this, [this]() {
        int mins = ui.timerSet->time().minute();
        int secs = ui.timerSet->time().second();
        if (!PT->ispaused() && mins == 0 && secs == 0) return;

        if (ui.workRadio->isChecked())
            ui.sessionLabel->setText("Working!");
        else if (ui.breakRadio->isChecked())
            ui.sessionLabel->setText("Break Time!");
        PT->startTimer(mins, secs);
        });

    connect(PT, &PomodoroTimer::playSound, this, [this]() {
        ui.sessionLabel->setText("Done!!");
        alarmPlayer->setSource(QUrl("qrc:/sound/alarm.wav"));
        alarmPlayer->play();
        if (ui.workRadio->isChecked())
            notif->showMessage("Cozy desk", "Work time over! Time to relax :)", QSystemTrayIcon::Information, 3000);
        else if (ui.breakRadio->isChecked())
            notif->showMessage("Cozy desk", "Break time over! Time to get back to work..", QSystemTrayIcon::Information, 3000);
        });

    connect(ui.pauseTime, &QPushButton::clicked, this, [this]() {
        PT->pauseTimer();
        alarmPlayer->stop();
        });

    connect(ui.resetTime, &QPushButton::clicked, this, [this]() {
        PT->resetTimer();
        ui.sessionLabel->setText("");

        ui.workRadio->setAutoExclusive(false);
        ui.breakRadio->setAutoExclusive(false);
        ui.workRadio->setChecked(false);
        ui.breakRadio->setChecked(false);
        ui.workRadio->setAutoExclusive(true);
        ui.breakRadio->setAutoExclusive(true);

        ui.timerSet->setTime(QTime(0, 0, 0));

        });

    connect(PT, &PomodoroTimer::changeTime, this, [this](QString t) {
        ui.timeLabel->setText(t);
        });

    connect(ui.timerSet, &QTimeEdit::timeChanged, this, [this](const QTime& t) {
        if (PT->isActive())
            return;
        ui.timeLabel->setText(QString("%1:%2").arg(t.minute(), 2, 10, QChar('0')).arg(t.second(), 2, 10, QChar('0')));
        });

    connect(notif, &QSystemTrayIcon::messageClicked, this, [this]() {
        showNormal();
        raise();
        activateWindow();
        });



    //notes 

    notes = new Notes(ui.notesList, ui.noteEditor, ui.noteTitleEdit, this);
    notes->setup();

    connect(ui.btnNewNote, &QPushButton::clicked, notes, &Notes::newNote);
    connect(ui.btnSave, &QPushButton::clicked, notes, &Notes::saveCurrentNote);
    connect(ui.btnDeleteNote, &QPushButton::clicked, notes, &Notes::deleteCurrentNote);
    connect(ui.btnExportPdf, &QPushButton::clicked, notes, &Notes::exportAsPdf);
    connect(ui.btnBold, &QPushButton::clicked, notes, &Notes::toggleBold);
    connect(ui.btnHeading, &QPushButton::clicked, notes, &Notes::insertHeading);
    connect(ui.btnBullet, &QPushButton::clicked, notes, &Notes::insertBullet);



    // to do list

    connect(ui.addTask, &QPushButton::clicked, this, [this]() {
        QString task = ui.taskInput->text();
        if (task.isEmpty())
            return;
        QListWidgetItem* item = new QListWidgetItem(task);  //creates like a row 
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable); //  flag puts on/off & adds checkbox
        item->setCheckState(Qt::Unchecked);
        ui.taskList->addItem(item);
        ui.taskInput->clear();
        updateProg();
        });

    connect(ui.delTask, &QPushButton::clicked, this, [this]() {
        int row = ui.taskList->currentRow();
        if (row == -1) return;
        ui.taskList->takeItem(row);
        updateProg();
        });

    connect(ui.taskList, &QListWidget::itemChanged, this, [this](QListWidgetItem* item) {
        QFont font = item->font();
        font.setStrikeOut(item->checkState() == Qt::Checked);
        item->setFont(font);
        updateProg();
        });

    // ---------------------------------------------------------------
    //SIDE BAR
    //----------------------------------------------------------------

    ui.stackedWidget->setCurrentIndex(0); // Start on HomeScreen
    ui.sideBar->raise();
    ui.sideBar->setMouseTracking(true);
    ui.sideBar->installEventFilter(this);

    const int collapsedWidth = ui.sideBar->width(); // e.g. 24
    ui.sideBar->setMaximumWidth(collapsedWidth);
    ui.sideBar->setMinimumWidth(collapsedWidth);

    // Navigation buttons inside sideBar (shown when expanded)
    auto* btnHome = new QPushButton("Home", ui.sideBar);
    btnHome->setGeometry(8, 30, 134, 32);
    btnHome->hide();

    auto* btnNotes = new QPushButton("Notes", ui.sideBar);
    btnNotes->setGeometry(8, 70, 134, 32);
    btnNotes->hide();

    connect(btnHome, &QPushButton::clicked, this, [this]() {
        ui.stackedWidget->setCurrentIndex(0); // HomeScreen
        ui.sideBar->raise();
        });

    connect(btnNotes, &QPushButton::clicked, this, [this]() {
        ui.stackedWidget->setCurrentIndex(1); // NotesScreen
        ui.sideBar->raise();
        });

    updateProg();
}

void CozyDeskFinal::applyShadow(QWidget* widget)
{
    QGraphicsDropShadowEffect* s =
        new QGraphicsDropShadowEffect(widget);

    s->setBlurRadius(25);
    s->setXOffset(0);
    s->setYOffset(5);

    s->setColor(QColor(80, 100, 140, 45));

    widget->setGraphicsEffect(s);
}

//todolist progress chart 

void CozyDeskFinal::updateProg() {
    int total = ui.taskList->count();
    int done = 0;
    for (int i = 0; i < total; i++)
        if (ui.taskList->item(i)->checkState() == Qt::Checked)
            done++;

    ui.donut->setProgress(done, total);
    ui.doneLabel->setText("Done: " + QString::number(done));
    ui.remainingLabel->setText("Remaining: " + QString::number(total - done));
}

bool CozyDeskFinal::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == ui.sideBar) {
        const int collapsedWidth = 24; // Match your collapsed sideBar width
        const int expandedWidth = 150;

        if (event->type() == QEvent::Enter) {
            ui.sideBar->setMinimumWidth(expandedWidth);
            ui.sideBar->setMaximumWidth(expandedWidth);
            ui.sideBar->resize(expandedWidth, ui.sideBar->height());
            ui.sideBar->raise();
            for (auto* btn : ui.sideBar->findChildren<QPushButton*>()) {
                btn->show();
            }
        }
        else if (event->type() == QEvent::Leave) {
            if (!ui.sideBar->rect().contains(ui.sideBar->mapFromGlobal(QCursor::pos()))) {
                for (auto* btn : ui.sideBar->findChildren<QPushButton*>()) {
                    btn->hide();
                }
                ui.sideBar->setMinimumWidth(collapsedWidth);
                ui.sideBar->setMaximumWidth(collapsedWidth);
                ui.sideBar->resize(collapsedWidth, ui.sideBar->height());
            }
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

CozyDeskFinal::~CozyDeskFinal()
{
}