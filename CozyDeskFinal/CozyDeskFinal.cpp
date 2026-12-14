#include "CozyDeskFinal.h"
#include "MusicPlayer.h"
#include "Pet.h"
#include "PomodoroTimer.h"
#include "Notes.h"
#include <QTime>
#include <QListWidget>
#include <QFileInfo>
#include <QFile>
#include <QDir>
#include <QCoreApplication>
#include <QWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QCheckBox>
#include <QLineEdit>
#include <QEvent>
#include <QWheelEvent>
#include <QScrollBar>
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
#include <QVBoxLayout>
#include <QGraphicsDropShadowEffect>
#include <QLabel>
#include <QColor>
#include <QScrollArea>
#include <QResizeEvent>
#include <QPixmap>
#include <QPalette>
#include <QtGlobal>

// Sidebar widths for collapsed and expanded states
constexpr int kCollapsedSideBarWidth = 24;
constexpr int kExpandedSideBarWidth = 150;

// better scroll bar css, this HAS to be put here.
const QString kSlimScrollBarStyle =
"QScrollBar:vertical {"
"    width: 10px;"
"    background: #EFF3FC;"
"    margin: 4px 2px 4px 0px;"
"    border-radius: 5px;"
"}"
"QScrollBar::handle:vertical {"
"    background: #8FA3D1;"
"    min-height: 28px;"
"    border-radius: 5px;"
"}"
"QScrollBar::handle:vertical:hover {"
"    background: #526287;"
"}"
"QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {"
"    height: 0px; width: 0px; background: transparent; border: none;"
"}"
"QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {"
"    background: transparent;"
"}";

// Searches standard paths for an icon and returns an empty QIcon if missing or invalid
static QIcon loadIconAsset(const QString& relativePath)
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

// Moves a page's direct child widgets into a scrollable container sized to fit them
static QScrollArea* wrapPageInScrollArea(QWidget* page, const QSize& minContentSize, int padding = 24)
{
    if (!page) {
        return nullptr;
    }

    if (page->layout()) {
        delete page->layout();
    }

    auto* outerLayout = new QVBoxLayout(page);
    outerLayout->setContentsMargins(0, 0, 0, 0);
    outerLayout->setSpacing(0);

    auto* scrollArea = new QScrollArea(page);
    scrollArea->setWidgetResizable(false);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    if (auto* vBar = scrollArea->verticalScrollBar()) {
        vBar->setStyleSheet(kSlimScrollBarStyle);
    }

    int maxRight = minContentSize.width();
    int maxBottom = minContentSize.height();

    const auto directChildren = page->findChildren<QWidget*>(Qt::FindDirectChildrenOnly);
    for (QWidget* child : directChildren) {
        if (child == scrollArea) {
            continue;
        }
        const QRect g = child->geometry();
        maxRight = qMax(maxRight, g.right() + padding);
        maxBottom = qMax(maxBottom, g.bottom() + padding);
    }

    const QSize finalSize(maxRight, maxBottom);

    auto* container = new QWidget();
    container->setObjectName("scrollContent");
    container->setMinimumSize(finalSize);
    container->resize(finalSize);

    for (QWidget* child : directChildren) {
        if (child == scrollArea) {
            continue;
        }
        const QPoint pos = child->pos();
        child->setParent(container);
        child->move(pos);
        child->show();
    }

    scrollArea->setWidget(container);
    outerLayout->addWidget(scrollArea);
    return scrollArea;
}

CozyDeskFinal::CozyDeskFinal(QWidget* parent)
    : QMainWindow(parent)
{
    ui.setupUi(this);

    // Reserve a fixed 24px gutter so stackedWidget never shifts when sideBar overlays
    if (!ui.centralWidget->layout()) {
        auto* mainLayout = new QHBoxLayout(ui.centralWidget);
        mainLayout->setContentsMargins(0, 0, 0, 0);
        mainLayout->setSpacing(0);

        auto* sidebarGutter = new QWidget(ui.centralWidget);
        sidebarGutter->setFixedWidth(kCollapsedSideBarWidth);
        sidebarGutter->setStyleSheet("background: transparent; border: none;");

        mainLayout->addWidget(sidebarGutter);
        mainLayout->addWidget(ui.stackedWidget, 1);
    }

    // Wrap all pages before applying shadows so manual positions and effects stay intact
    for (int i = 0; i < ui.stackedWidget->count(); ++i) {
        wrapPageInScrollArea(ui.stackedWidget->widget(i), QSize(1160, 800));
    }

    applyShadow(ui.musicFrame);
    applyShadow(ui.notesFrame);
    applyShadow(ui.timerFrame);
    applyShadow(ui.todolistFrame);
    applyShadow(ui.Dwidget);
    applyShadow(ui.Rwidget);
    applyShadow(ui.chartFrame);
    applyShadow(ui.sideBar);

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

    // stuff for the buttons & icons (24x24 in petsprites/)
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

    // music player stuffs
    MP = new MusicPlayer(this);
    ui.volSlider->hide();
    ui.playButton->setText("▶");

    QPixmap pix(":/CozyDeskFinal/musicNote.png");
    ui.musicLabel->setPixmap(pix.scaled(35, 35, Qt::KeepAspectRatio, Qt::SmoothTransformation));

    // user does smt > code reacts
    connect(ui.fileButton, &QPushButton::clicked, this, [this]() {
        QStringList files = QFileDialog::getOpenFileNames(this, "Select a song", "",
            "Audio Files (*.mp3 *.wav *.flac *.ogg)");
        if (files.isEmpty())
            return;

        MP->loadfiles(files);
        ui.songDropdown->blockSignals(true);
        ui.songDropdown->clear();
        for (const QString& songFile : MP->getPlaylist()) {
            QFileInfo info(songFile);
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
                QMessageBox msg(this);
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

    // song timestamp label
    auto formatTime = [](qint64 ms) {
        int total = static_cast<int>(ms / 1000);
        return QString("%1:%2").arg(total / 60).arg(total % 60, 2, 10, QChar('0'));
        };

    QLabel* songTimeLabel = ui.songTimeLabel;
    songTimeLabel->setText("0:00 / 0:00");   

    connect(MP, &MusicPlayer::positionChange, this, [this, songTimeLabel, formatTime](qint64 p) {
        qint64 dur = MP->getDuration();
        songTimeLabel->setText(formatTime(p) + " / " + formatTime(dur));   
        if (dur <= 0) {
            return;
        }
        ui.playerSlider->blockSignals(true);
        ui.playerSlider->setValue(static_cast<int>(p * 1000 / dur));
        ui.playerSlider->blockSignals(false);
        });

    connect(MP, &MusicPlayer::durationChange, this, [this, songTimeLabel, formatTime](qint64 d) {
        ui.playerSlider->setMaximum(1000);
        songTimeLabel->setText("0:00 / " + formatTime(d));  
        });

    // song changes > update the dropdown menu > dont trigger extra plays
    connect(MP, &MusicPlayer::songChange, this, [this](QString) {
        ui.songDropdown->blockSignals(true);
        ui.songDropdown->setCurrentIndex(MP->getSongIndex());
        ui.songDropdown->blockSignals(false);
        });

    connect(ui.repeatButton, &QPushButton::clicked, this, [this]() {
        MP->toggleRepeat();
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
        if (!PT->ispaused() && mins == 0 && secs == 0) {
            return;
        }

        if (ui.workRadio->isChecked()) {
            ui.sessionLabel->setText("Working!");
        }
        else if (ui.breakRadio->isChecked()) {
            ui.sessionLabel->setText("Break Time!");
        }
        PT->startTimer(mins, secs);
        });

    connect(PT, &PomodoroTimer::playSound, this, [this]() {
        ui.sessionLabel->setText("Done!!");
        alarmPlayer->setSource(QUrl("qrc:/sound/alarm.wav"));
        alarmPlayer->play();
        if (ui.workRadio->isChecked()) {
            notif->showMessage("Cozy desk", "Work time over! Time to relax :)", QSystemTrayIcon::Information, 3000);
        }
        else if (ui.breakRadio->isChecked()) {
            notif->showMessage("Cozy desk", "Break time over! Time to get back to work..", QSystemTrayIcon::Information, 3000);
        }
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
        if (PT->isActive()) {
            return;
        }
        ui.timeLabel->setText(QString("%1:%2").arg(t.minute(), 2, 10, QChar('0')).arg(t.second(), 2, 10, QChar('0')));
        });

    connect(notif, &QSystemTrayIcon::messageClicked, this, [this]() {
        showNormal();
        raise();
        activateWindow();
        });

    // notes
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
    ui.taskList->setSpacing(6);
    ui.taskList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ui.taskList->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    ui.taskList->installEventFilter(this);
    ui.taskList->viewport()->installEventFilter(this);

    if (auto* vBar = ui.taskList->verticalScrollBar()) {
        vBar->setStyleSheet(kSlimScrollBarStyle);
    }

    auto addTaskFromInput = [this]() {
        const QString task = ui.taskInput->text().trimmed();
        if (task.isEmpty()) {
            return;
        }

        auto* item = new QListWidgetItem(ui.taskList);
        item->setFlags((item->flags() & ~Qt::ItemIsUserCheckable) | Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        item->setCheckState(Qt::Unchecked);
        item->setSizeHint(QSize(0, 48));

        auto* rowWidget = new QWidget(ui.taskList);
        rowWidget->setAttribute(Qt::WA_TranslucentBackground);
        rowWidget->setStyleSheet("background: transparent; border: none;");

        auto* rowLayout = new QHBoxLayout(rowWidget);
        rowLayout->setContentsMargins(12, 8, 12, 8);
        rowLayout->setSpacing(12);
        rowLayout->setAlignment(Qt::AlignVCenter);

        auto* checkBox = new QCheckBox(task, rowWidget);
        checkBox->setStyleSheet("color: #1E2230; font-size: 13px; background: transparent; border: none;");

        auto* removeBtn = new QPushButton(rowWidget);
        removeBtn->setIcon(loadIconAsset("petsprites/trash.png"));
        removeBtn->setIconSize(QSize(16, 16));
        removeBtn->setFixedSize(28, 28);
        removeBtn->setCursor(Qt::PointingHandCursor);
        removeBtn->setToolTip("Delete task");
        removeBtn->setStyleSheet(
            "QPushButton { background-color: transparent; border: none; border-radius: 6px; padding: 0px; min-width: 28px; max-width: 28px; min-height: 28px; max-height: 28px; }"
            "QPushButton:hover { background-color: #DCE4F7; }"
            "QPushButton:pressed { background-color: #B9C7E8; }"
        );

        rowLayout->addWidget(checkBox, 1, Qt::AlignVCenter);
        rowLayout->addWidget(removeBtn, 0, Qt::AlignVCenter);

        ui.taskList->addItem(item);
        ui.taskList->setItemWidget(item, rowWidget);

        connect(checkBox, &QCheckBox::toggled, this, [this, item, checkBox](bool checked) {
            QFont f = checkBox->font();
            f.setStrikeOut(checked);
            checkBox->setFont(f);
            item->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
            updateProg();
            });

        connect(removeBtn, &QPushButton::clicked, this, [this, item]() {
            const int row = ui.taskList->row(item);
            if (row >= 0) {
                delete ui.taskList->takeItem(row);
                updateProg();
            }
            });

        ui.taskInput->clear();
        updateProg();
        };

    connect(ui.addTask, &QPushButton::clicked, this, addTaskFromInput);
    connect(ui.taskInput, &QLineEdit::returnPressed, this, addTaskFromInput);

    connect(ui.taskList, &QListWidget::itemChanged, this, [this](QListWidgetItem*) {
        updateProg();
        });

    // ---------------------------------------------------------------
    // SIDE BAR (true overlay on centralWidget, outside mainLayout)
    // ---------------------------------------------------------------
    ui.stackedWidget->setCurrentIndex(0);
    ui.sideBar->setParent(ui.centralWidget);
    ui.sideBar->setGeometry(0, 0, kCollapsedSideBarWidth, ui.centralWidget->height());
    ui.sideBar->raise();
    ui.sideBar->show();
    ui.sideBar->setMouseTracking(true);
    ui.sideBar->installEventFilter(this);

    auto* btnMenu = new QPushButton(ui.sideBar);
    btnMenu->setObjectName("btnMenu");
    btnMenu->setIcon(loadIconAsset("petsprites/menu.png"));
    btnMenu->setIconSize(QSize(16, 16));
    btnMenu->setGeometry(2, 6, 20, 24);
    btnMenu->setCursor(Qt::PointingHandCursor);
    btnMenu->setFlat(true);
    btnMenu->setStyleSheet(
        "QPushButton { background: transparent; border: none; padding: 0px; }"
        "QPushButton:hover { background: rgba(143, 163, 209, 0.25); border-radius: 4px; }"
    );
    btnMenu->show();

    auto* btnHome = new QPushButton("Home", ui.sideBar);
    btnHome->setObjectName("btnHome");
    btnHome->setGeometry(8, 40, 134, 32);
    btnHome->hide();

    auto* btnNotes = new QPushButton("Notes", ui.sideBar);
    btnNotes->setObjectName("btnNotes");
    btnNotes->setGeometry(8, 80, 134, 32);
    btnNotes->hide();

    auto setSideBarExpanded = [this, btnHome, btnNotes](bool expanded) {
        ui.sideBar->setGeometry(
            0, 0,
            expanded ? kExpandedSideBarWidth : kCollapsedSideBarWidth,
            ui.centralWidget->height()
        );
        ui.sideBar->raise();
        btnHome->setVisible(expanded);
        btnNotes->setVisible(expanded);
        };

    connect(btnMenu, &QPushButton::clicked, this, [btnHome, setSideBarExpanded]() {
        setSideBarExpanded(!btnHome->isVisible());
        });

    connect(btnHome, &QPushButton::clicked, this, [this, setSideBarExpanded]() {
        ui.stackedWidget->setCurrentIndex(0);
        setSideBarExpanded(false);
        });

    connect(btnNotes, &QPushButton::clicked, this, [this, setSideBarExpanded]() {
        ui.stackedWidget->setCurrentIndex(1);
        setSideBarExpanded(false);
        });

    updateProg();
}

void CozyDeskFinal::resizeEvent(QResizeEvent* event)
{
    QMainWindow::resizeEvent(event);

    QPixmap bg("petsprites/bg.jpeg");
    if (!bg.isNull() && width() > 0 && height() > 0) {
        QPalette pal = palette();
        pal.setBrush(QPalette::Window, bg.scaled(size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
        setPalette(pal);
    }

    if (ui.sideBar && ui.centralWidget) {
        auto* btnHome = ui.sideBar->findChild<QPushButton*>("btnHome");
        const int w = (btnHome && btnHome->isVisible()) ? kExpandedSideBarWidth : kCollapsedSideBarWidth;
        ui.sideBar->setGeometry(0, 0, w, ui.centralWidget->height());
        ui.sideBar->raise();
    }
}

void CozyDeskFinal::applyShadow(QWidget* widget)
{
    auto* s = new QGraphicsDropShadowEffect(widget);
    s->setBlurRadius(25);
    s->setXOffset(0);
    s->setYOffset(5);
    s->setColor(QColor(80, 100, 140, 45));
    widget->setGraphicsEffect(s);
}

void CozyDeskFinal::updateProg()
{
    int total = ui.taskList->count();
    int done = 0;
    for (int i = 0; i < total; ++i) {
        if (ui.taskList->item(i)->checkState() == Qt::Checked) {
            ++done;
        }
    }

    ui.donut->setProgress(done, total);
    ui.doneLabel->setText("Done: " + QString::number(done));
    ui.remainingLabel->setText("Remaining: " + QString::number(total - done));
}

bool CozyDeskFinal::eventFilter(QObject* watched, QEvent* event)
{
    if ((watched == ui.taskList || watched == ui.taskList->viewport()) && event->type() == QEvent::Wheel) {
        auto* wheelEvent = static_cast<QWheelEvent*>(event);
        QScrollBar* vBar = ui.taskList->verticalScrollBar();
        if (vBar) {
            const QPoint pixelDelta = wheelEvent->pixelDelta();
            const QPoint angleDelta = wheelEvent->angleDelta();

            int delta = 0;
            if (!pixelDelta.isNull()) {
                delta = -pixelDelta.y();
            }
            else if (!angleDelta.isNull()) {
                delta = -(angleDelta.y() * 3 * 48) / 120;
            }

            vBar->setValue(vBar->value() + delta);
        }
        wheelEvent->accept();
        return true;
    }

    if (watched == ui.sideBar) {
        if (event->type() == QEvent::Enter) {
            ui.sideBar->setGeometry(0, 0, kExpandedSideBarWidth, ui.centralWidget->height());
            ui.sideBar->raise();
            for (auto* btn : ui.sideBar->findChildren<QPushButton*>()) {
                btn->show();
            }
        }
        else if (event->type() == QEvent::Leave) {
            if (!ui.sideBar->rect().contains(ui.sideBar->mapFromGlobal(QCursor::pos()))) {
                for (auto* btn : ui.sideBar->findChildren<QPushButton*>()) {
                    if (btn->objectName() != "btnMenu") {
                        btn->hide();
                    }
                }
                ui.sideBar->setGeometry(0, 0, kCollapsedSideBarWidth, ui.centralWidget->height());
                ui.sideBar->raise();
            }
        }
    }

    return QMainWindow::eventFilter(watched, event);
}

CozyDeskFinal::~CozyDeskFinal() = default;