#include "lib.cpp"
#include <cstdio>
#include <QFile>
#include <QTextStream>

// Image mode:  qrh img  <png> <expected> ...
// Matrix mode: qrh mtx  <grid.txt> <expected>     (grid = rows of 0/1, 1 = dark)
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QString mode = argc > 1 ? argv[1] : "img";
    if (mode == "mtx") {
        QFile f(argv[2]); f.open(QIODevice::ReadOnly);
        QVector<uchar> m; int size = 0;
        QTextStream ts(&f);
        while (!ts.atEnd()) {
            QString ln = ts.readLine().trimmed(); if (ln.isEmpty()) continue;
            size = ln.size();
            for (QChar ch : ln) m.append(ch == '1' ? 1 : 0);
        }
        QByteArray out; bool r = decodeQRMatrix(m, size, out);
        bool match = r && out == QByteArray(argv[3]);
        printf("%s size=%d -> %s\n", match ? "OK  " : "FAIL", size, r ? out.constData() : "(no decode)");
        return match ? 0 : 1;
    }
    int ok = 0, n = 0;
    for (int i = 2; i + 1 < argc; i += 2) {
        QImage img(argv[i]); QByteArray out; bool r = !img.isNull() && decodeQRImage(img, out); n++;
        bool match = r && out == QByteArray(argv[i + 1]);
        printf("%s %s -> %s\n", match ? "OK  " : "FAIL", argv[i], r ? out.left(60).constData() : "(no decode)"); ok += match;
    }
    printf("%d/%d\n", ok, n); return 0;
}
