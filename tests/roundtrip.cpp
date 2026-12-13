// Round-trip test: encode with Nayuki (our generator), render to an image, decode with our decoder.
#include "lib.cpp"              // the decoder (main.cpp with gui_main), provides decodeQRImage + qrgen
#include <cstdio>
#include <string>
#include <vector>
using Ecc = qrcodegen::QrCode::Ecc;
static int ok = 0, bad = 0;
static void check(const std::string &n, bool c) { printf("%s %s\n", c ? "PASS" : "FAIL", n.c_str()); (c ? ok : bad)++; }
static bool roundtripText(const QByteArray &text, Ecc ecl, int scale) {
    qrcodegen::QrCode qr = qrgen::encodeText(text, ecl);
    QImage img = qrgen::render(qr, scale, 4);
    QByteArray outb; return decodeQRImage(img, outb) && outb == text;
}
static bool roundtripBytes(const QByteArray &data, Ecc ecl, int scale) {
    qrcodegen::QrCode qr = qrgen::encodeBytes(data, ecl);
    QImage img = qrgen::render(qr, scale, 4);
    QByteArray outb; return decodeQRImage(img, outb) && outb == data;
}
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    const Ecc levels[4] = {Ecc::LOW, Ecc::MEDIUM, Ecc::QUARTILE, Ecc::HIGH};
    const char *lv[4] = {"L", "M", "Q", "H"};
    // text payloads of growing size, every level
    for (int li = 0; li < 4; ++li) {
        for (int n : {5, 20, 60, 150, 400, 800, 1200}) {
            QByteArray t; for (int i = 0; i < n; ++i) t += char('A' + (i * 7 + n) % 26);
            bool overflow = false; try { qrgen::encodeText(t, levels[li]); } catch (...) { overflow = true; }
            if (overflow) continue;
            check(std::string("text n=") + std::to_string(n) + " ecc=" + lv[li], roundtripText(t, levels[li], 6));
        }
    }
    // binary wallet-like payloads (the real use case): ~1KB JSON-ish bytes incl. all byte values
    for (int li = 0; li < 2; ++li) {   // L and M (a 1KB file needs lower EC to stay a sane size)
        QByteArray wal = "{\"format\":\"evote-wallet\",\"version\":4,\"pub\":\"E2";
        for (int i = 0; i < 64; ++i) wal += "a";
        wal += "\",\"ct\":\""; for (int i = 0; i < 700; ++i) wal += char(33 + (i % 90)); wal += "\"}";
        check(std::string("binary wallet ~") + std::to_string(wal.size()) + "B ecc=" + lv[li], roundtripBytes(wal, levels[li], 5));
    }
    // raw binary with every byte value 0..255
    QByteArray allbytes; for (int i = 0; i < 256; ++i) allbytes += char(i);
    check("binary all 256 byte values ecc=Q", roundtripBytes(allbytes, Ecc::QUARTILE, 6));
    printf("%s\n", bad ? (std::string("FAILURES: ") + std::to_string(bad)).c_str() : (std::string("ALL PASS (") + std::to_string(ok) + ")").c_str());
    return bad ? 1 : 0;
}
