/*
 * Qt Widgets front end for Connect, written for the OS/2 / ArcaOS port: the
 * original screens need a QML library that is not there. The game rules and
 * the solver are the original ones. Licence: MIT, like the game (see LICENSE).
 */
#include <QApplication>
#include <QElapsedTimer>
#include <QFileDialog>
#include <QHash>
#include <QLabel>
#include <QListWidget>
#include <QMainWindow>
#include <QMenuBar>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QSettings>
#include <QSoundEffect>
#include <QSplitter>
#include <QStatusBar>
#include <QUrl>
#include <QVector>
#include <cstdio>
#include <cstdlib>

#include "../gamelogic.h"
#include "os2keys.h"

static QColor shade(const QString &name)
{
    static const QHash<QString, QString> table = {
        {"red", "#f44336"}, {"blue", "#2196f3"}, {"teal", "#009688"}, {"yellow", "#ffeb3b"},
        {"orange", "#ff9800"}, {"cyan", "#00bcd4"}, {"pink", "#e91e63"}, {"brown", "#795548"},
        {"purple", "#9c27b0"}, {"lightGreen", "#8bc34a"}, {"indigo", "#3f51b5"},
        {"blueGrey", "#607d8b"}, {"lime", "#cddc39"}, {"deepPurple", "#673ab7"},
        {"amber", "#ffc107"}, {"lightBlue", "#03a9f4"}, {"green", "#4caf50"},
        {"deepOrange", "#ff5722"}, {"black", "#202020"}, {"white", "#ffffff"}, {"grey", "#9e9e9e"}};
    return QColor(table.value(name, "#9e9e9e"));
}

class Board : public QWidget
{
public:
    GameLogic *logic;
    int rows = 0, columns = 0;
    bool finished = false;
    bool pressed = false;
    QVector<QString> grid, dots, across, down;

    Board(GameLogic *game, QWidget *parent) : QWidget(parent), logic(game)
    {
        setMinimumSize(300, 300);
    }

    void reset()
    {
        rows = logic->height();
        columns = logic->width();
        grid.fill("grey", rows * columns);
        dots.fill(QString(), rows * columns);
        across.fill(QString(), rows * columns);
        down.fill(QString(), rows * columns);
        finished = false;
        pressed = false;
        update();
    }

    bool inside(int r, int c) const { return r >= 0 && r < rows && c >= 0 && c < columns; }

    void set(QVector<QString> &list, int r, int c, const QString &value)
    {
        if (inside(r, c)) {
            list[r * columns + c] = value;
            update();
        }
    }

protected:
    qreal cell() const
    {
        return rows ? qMin(width() / qreal(columns), height() / qreal(rows)) * 0.96 : 1;
    }

    QPointF origin() const
    {
        return QPointF((width() - cell() * columns) / 2, (height() - cell() * rows) / 2);
    }

    QPointF centre(int r, int c) const
    {
        return origin() + QPointF((c + 0.5) * cell(), (r + 0.5) * cell());
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.fillRect(rect(), QColor("#fafafa"));
        p.setRenderHint(QPainter::Antialiasing);
        const qreal s = cell();
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < columns; ++c) {
                const QString &g = grid.at(r * columns + c);
                QColor fill = shade(g);
                fill.setAlphaF(g == "grey" ? 0.15 : 0.30);
                p.setPen(QPen(shade(g).darker(120), s / 60));
                p.setBrush(fill);
                p.drawRoundedRect(QRectF(origin() + QPointF(c * s, r * s), QSizeF(s, s)).adjusted(1, 1, -1, -1), s / 12, s / 12);
            }
        }
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < columns; ++c) {
                const int i = r * columns + c;
                if (!across.at(i).isEmpty() && c + 1 < columns) {
                    p.setPen(QPen(shade(across.at(i)), s * 0.36, Qt::SolidLine, Qt::RoundCap));
                    p.drawLine(centre(r, c), centre(r, c + 1));
                }
                if (!down.at(i).isEmpty() && r + 1 < rows) {
                    p.setPen(QPen(shade(down.at(i)), s * 0.36, Qt::SolidLine, Qt::RoundCap));
                    p.drawLine(centre(r, c), centre(r + 1, c));
                }
            }
        }
        p.setPen(Qt::NoPen);
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < columns; ++c) {
                const QString &d = dots.at(r * columns + c);
                if (!d.isEmpty()) {
                    p.setBrush(shade(d));
                    p.drawEllipse(centre(r, c), s * 0.37, s * 0.37);
                }
            }
        }
    }

    bool cellAt(const QPointF &pos, int &r, int &c) const
    {
        const QPointF at = pos - origin();
        r = int(at.y() < 0 ? -1 : at.y() / cell());
        c = int(at.x() < 0 ? -1 : at.x() / cell());
        return inside(r, c);
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        int r, c;
        if (!finished && event->button() == Qt::LeftButton && cellAt(event->position(), r, c)) {
            pressed = true;
            logic->startPath(r, c);
        }
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        int r, c;
        if (pressed && !finished && cellAt(event->position(), r, c))
            logic->movePath(r, c);
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (!pressed || finished)
            return;
        pressed = false;
        int r, c;
        cellAt(event->position(), r, c);
        logic->endPath(qBound(0, r, rows - 1), qBound(0, c, columns - 1));
    }
};

class Window : public QMainWindow
{
public:
    Window()
    {
        logic = new GameLogic;      // never deleted: its solver thread has no way to stop
        auto *split = new QSplitter(this);
        list = new QListWidget(split);
        board = new Board(logic, split);
        split->setStretchFactor(1, 1);
        split->setSizes({150, 550});
        setCentralWidget(split);
        setWindowTitle("Connect");

        static const char *kinds[] = {"easy", "medium", "hard", "expert"};
        static const char *titles[] = {"Easy", "Medium", "Hard", "Expert"};
        for (int k = 0; k < 4; ++k) {
            for (int n = 1; n <= 5; ++n) {
                names << QString("%1-%2").arg(kinds[k]).arg(n);
                labels << QString("%1 %2").arg(titles[k]).arg(n);
            }
        }
        list->addItems(labels);
        for (int i = 0; i < names.size(); ++i)
            mark(i);

        wire();
        buildMenus();
        connect(list, &QListWidget::currentRowChanged, this, [this](int row) {
            if (row >= 0)
                load(row);
        });

        QSettings settings;
        if (!restoreGeometry(settings.value("geometry").toByteArray()))
            resize(720, 600);
        const int last = names.indexOf(settings.value("level").toString());
        list->setCurrentRow(last < 0 ? 0 : last);
    }

protected:
    void closeEvent(QCloseEvent *event) override
    {
        QSettings settings;
        settings.setValue("geometry", saveGeometry());
        if (level >= 0)
            settings.setValue("level", names.at(level));
        event->accept();
    }

private:
    GameLogic *logic;
    Board *board;
    QListWidget *list;
    QStringList names, labels;
    int level = -1;
    bool solving = false;

    void play(const char *name)
    {
        static QHash<QString, QSoundEffect *> sounds;
        QSoundEffect *&sound = sounds[name];
        if (!sound) {
            sound = new QSoundEffect(qApp);
            sound->setSource(QUrl(QString("qrc:/sounds/%1.wav").arg(name)));
        }
        sound->play();
    }

    void mark(int i)
    {
        const bool solved = QSettings().value("solved/" + names.at(i)).toBool();
        list->item(i)->setText(labels.at(i) + (solved ? "   *" : ""));
    }

    void load(int row)
    {
        level = row;
        solving = false;
        statusBar()->showMessage("Join the dots of the same colour and fill the board.");
        logic->loadLevel(":/levels/" + names.at(row) + ".txt");
    }

    void wire()
    {
        connect(logic, &GameLogic::loadFinished, this, [this] {
            board->reset();
            logic->displayCircles();
        });
        connect(logic, &GameLogic::loadFailed, this, [this](const QString &message) {
            QMessageBox::warning(this, "Connect", message);
        });
        connect(logic, &GameLogic::hideAll, this, [this] {
            board->dots.fill(QString());
            board->across.fill(QString());
            board->down.fill(QString());
            board->grid.fill("grey");
            board->update();
        });
        connect(logic, &GameLogic::changeGridColor, this, [this](int r, int c, const QString &colour) {
            board->set(board->grid, r, c, colour);
        });
        connect(logic, &GameLogic::showCircle, this, [this](int r, int c, const QString &colour) {
            board->set(board->dots, r, c, colour);
        });
        connect(logic, &GameLogic::hideCircle, this, [this](int r, int c) {
            board->set(board->dots, r, c, QString());
        });
        connect(logic, &GameLogic::showLine, this, [this](int r, int c, bool vertical, const QString &colour) {
            board->set(vertical ? board->down : board->across, r, c, colour);
        });
        connect(logic, &GameLogic::hideLine, this, [this](int r, int c, bool vertical) {
            board->set(vertical ? board->down : board->across, r, c, QString());
        });
        connect(logic, &GameLogic::playConnectedSound, this, [this] { play("join"); });
        connect(logic, &GameLogic::playDisconnectedSound, this, [this] { play("pop"); });
        connect(logic, &GameLogic::gameNeedFill, this, [this] {
            play("fill");
            statusBar()->showMessage("Almost there: the whole board still has to be filled.");
        });
        connect(logic, &GameLogic::gameFinished, this, [this] {
            play("win");
            board->finished = true;
            if (level >= 0) {
                QSettings().setValue("solved/" + names.at(level), true);
                mark(level);
            }
            statusBar()->showMessage("Solved! Press Page Down for the next level.");
        });
        connect(logic, &GameLogic::solveFinished, this, [this](int ms) {
            solving = false;
            board->finished = true;
            statusBar()->showMessage(QString("Solution found in %1 ms").arg(ms));
        });
        connect(logic, &GameLogic::noSolution, this, [this] {
            solving = false;
            statusBar()->showMessage("No solution found.");
        });
    }

    void buildMenus()
    {
        QMenu *game = menuBar()->addMenu("&Game");
        auto add = [this](QMenu *menu, const QString &text, const QKeySequence &keys, auto slot) {
            QAction *action = menu->addAction(text);
            action->setShortcut(keys);
            connect(action, &QAction::triggered, this, slot);
        };
        add(game, "&Restart", QKeySequence("F2"), [this] {
            if (!solving) {
                logic->restart();
                statusBar()->showMessage("Restarted.");
            }
        });
        add(game, "&Previous level", QKeySequence(Qt::Key_PageUp), [this] {
            if (!solving && level > 0)
                list->setCurrentRow(level - 1);
        });
        add(game, "&Next level", QKeySequence(Qt::Key_PageDown), [this] {
            if (!solving)
                list->setCurrentRow((level + 1) % names.size());
        });
        add(game, "&Open level file...", QKeySequence("Ctrl+O"), [this] {
            if (solving)
                return;
            const QString file = QFileDialog::getOpenFileName(this, "Open a level");
            if (file.isEmpty())
                return;
            level = -1;
            list->setCurrentRow(-1);
            logic->loadLevel(file);
        });
        add(game, "Show &solution", QKeySequence("F5"), [this] {
            if (solving)
                return;
            if (!logic->canSolve()) {
                QMessageBox::information(this, "Connect", "This level is too big for the solver.");
                return;
            }
            solving = true;
            statusBar()->showMessage("Solving... this may take a while.");
            logic->restart();
            board->finished = true;
            logic->solve();
        });
        game->addSeparator();
        add(game, "&Quit", QKeySequence("Ctrl+X"), [this] { close(); });
        QMenu *help = menuBar()->addMenu("&Help");
        add(help, "&How to play", QKeySequence("F1"), [this] {
            QMessageBox::information(this, "Connect",
                    "Drag from a dot to the other dot of the same colour.\n"
                    "Join every pair and fill the whole board. Paths may not cross.\n\n"
                    "F2 restart, Page Up / Page Down other level, F5 show the solution.");
        });
        add(help, "&About", QKeySequence(), [this] {
            QMessageBox::about(this, "Connect",
                    "Connect, by Zecong Hu (MIT licence)\nhttps://github.com/huzecong/Connect\n\n"
                    "Qt Widgets front end and sounds for OS/2 and ArcaOS by OS2World.");
        });
    }
};

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    app.setApplicationName("connect");
    app.setOrganizationName("flowconnect");
    new Os2Keys(&app);
    Window window;
    window.show();
    const int result = app.exec();
    // the solver thread is still waiting and multimedia can hang while unloading
    std::fflush(nullptr);
    std::_Exit(result);
}
