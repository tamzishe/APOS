#include <QApplication>
#include <QElapsedTimer>
#include <QImage>
#include <QLabel>
#include <cstdio>
#include <fstream>
#include <string>

static long rss_kb()
{
    std::ifstream f("/proc/self/status");
    std::string line;
    while (std::getline(f, line)) {
        if (line.rfind("VmRSS:", 0) == 0) {
            return std::stol(line.substr(6));
        }
    }
    return -1;
}

int main(int argc, char **argv)
{
    QElapsedTimer t;
    t.start();

    QApplication app(argc, argv);
    printf("QApplication ready: %lld ms, RSS %ld kB\n", t.elapsed(), rss_kb());

    QLabel w("Hello APOS");
    w.setAlignment(Qt::AlignCenter);
    w.setStyleSheet("background-color: #204060; color: white; font-size: 24px;");
    w.setFixedSize(240, 240);
    w.show();
    app.processEvents();
    printf("window shown: %lld ms, RSS %ld kB\n", t.elapsed(), rss_kb());

    for (int i = 0; i < 5; i++) {
        QElapsedTimer g;
        g.start();
        QImage img = w.grab().toImage().convertToFormat(QImage::Format_RGB16);
        printf("grab %d: %lld ms (%dx%d, %d bytes per line)\n", i, g.elapsed(),
               img.width(), img.height(), (int)img.bytesPerLine());
    }

    printf("total: %lld ms, RSS %ld kB\n", t.elapsed(), rss_kb());
    return 0;
}