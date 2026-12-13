#include <QApplication>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QFileDialog>
#include <QImage>
#include <QLabel>
#include <QTextEdit>
#include <QMessageBox>
#include <QTimer>
#include <QPixmap>
#include <QDateTime>
#include <QSplitter>
#include <QByteArray>
#include <QString>

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/objdetect.hpp>
#include <opencv2/videoio.hpp>

#include <string>
#include <vector>

static QString decodedToQString(const std::string &s)
{
    QByteArray ba(s.data(), static_cast<int>(s.size()));

    if (ba.isEmpty())
        return QString();

    bool printable = true;

    for (int i = 0; i < ba.size(); ++i) {
        uchar c = static_cast<uchar>(ba[i]);
        if (c < 32 && c != '\n' && c != '\r' && c != '\t') {
            printable = false;
            break;
        }
    }

    if (printable)
        return QString::fromUtf8(ba);

    return QString("hex: ") + QString::fromLatin1(ba.toHex(' '));
}

class MainWindow : public QWidget
{
    QLabel *imageLabel;
    QTextEdit *resultEdit;
    QPushButton *btnCamera;

    QTimer *timer;
    cv::VideoCapture capture;
    cv::QRCodeDetector qrDetector;

    bool cameraActive = false;
    QString lastCameraText;

public:
    MainWindow(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setWindowTitle("Qt 5.12 + OpenCV 4 QR Decoder");

        QVBoxLayout *root = new QVBoxLayout(this);

        QHBoxLayout *bar = new QHBoxLayout;

        QPushButton *btnOpen = new QPushButton("Open Image");
        btnCamera = new QPushButton("Start Camera");

        bar->addWidget(btnOpen);
        bar->addWidget(btnCamera);
        bar->addStretch(1);

        root->addLayout(bar);

        QSplitter *split = new QSplitter(Qt::Vertical);

        imageLabel = new QLabel;
        imageLabel->setMinimumSize(480, 360);
        imageLabel->setAlignment(Qt::AlignCenter);
        imageLabel->setStyleSheet(
            "background-color:#f2f2f2;"
            "border:1px solid #bbb;");

        resultEdit = new QTextEdit;
        resultEdit->setReadOnly(true);

        split->addWidget(imageLabel);
        split->addWidget(resultEdit);

        split->setStretchFactor(0, 3);
        split->setStretchFactor(1, 1);

        root->addWidget(split, 1);

        timer = new QTimer(this);

        connect(timer, &QTimer::timeout, this, [this]() {
            onTimer();
        });

        connect(btnOpen, &QPushButton::clicked, this, [this]() {
            openImage();
        });

        connect(btnCamera, &QPushButton::clicked, this, [this]() {
            toggleCamera();
        });
    }

    ~MainWindow()
    {
        if (timer)
            timer->stop();

        if (capture.isOpened())
            capture.release();
    }

private:
    static cv::Mat qImageToCvMatRGB(const QImage &image)
    {
        QImage converted = image.convertToFormat(QImage::Format_RGB888);

        cv::Mat mat(
            converted.height(),
            converted.width(),
            CV_8UC3,
            converted.bits(),
            converted.bytesPerLine());

        // Clone so the cv::Mat does not depend on the local QImage.
        return mat.clone();
    }

    void openImage()
    {
        stopCamera();

        QString fn = QFileDialog::getOpenFileName(
            this,
            "Open QR image",
            QString(),
            "Images (*.png *.jpg *.jpeg *.bmp *.gif *.webp)");

        if (fn.isEmpty())
            return;

        QImage img(fn);

        if (img.isNull()) {
            QMessageBox::warning(this, "OpenCV QR", "Could not load image.");
            return;
        }

        cv::Mat rgb = qImageToCvMatRGB(img);

        // false means: this frame is RGB, not a camera BGR frame.
        processFrame(rgb, false);
    }

    void toggleCamera()
    {
        if (cameraActive)
            stopCamera();
        else
            startCamera();
    }

    void startCamera()
    {
        if (cameraActive)
            return;

        if (capture.isOpened())
            capture.release();

        if (!capture.open(0)) {
            QMessageBox::warning(this, "OpenCV QR", "Could not open camera.");
            return;
        }

        capture.set(cv::CAP_PROP_FRAME_WIDTH, 640);
        capture.set(cv::CAP_PROP_FRAME_HEIGHT, 480);

        lastCameraText.clear();
        cameraActive = true;

        btnCamera->setText("Stop Camera");
        resultEdit->append("Camera started.");

        timer->start(66); // about 15 FPS
    }

    void stopCamera()
    {
        if (!cameraActive)
            return;

        timer->stop();

        if (capture.isOpened())
            capture.release();

        cameraActive = false;
        btnCamera->setText("Start Camera");

        resultEdit->append("Camera stopped.");
    }

    void onTimer()
    {
        if (!cameraActive || !capture.isOpened())
            return;

        cv::Mat frame;

        if (!capture.read(frame)) {
            resultEdit->append("Failed to read camera frame.");
            stopCamera();
            return;
        }

        // true means: camera frame, assumed BGR.
        processFrame(frame, true);
    }

    void processFrame(const cv::Mat &input, bool fromCamera)
    {
        if (input.empty())
            return;

        cv::Mat src8;

        if (input.depth() != CV_8U)
            input.convertTo(src8, CV_8U);
        else
            src8 = input;

        cv::Mat bgr;

        if (src8.channels() == 1) {
            cv::cvtColor(src8, bgr, cv::COLOR_GRAY2BGR);
        } else if (src8.channels() == 3) {
            if (fromCamera) {
                bgr = src8.clone();
            } else {
                // Image loaded from QImage is RGB.
                cv::cvtColor(src8, bgr, cv::COLOR_RGB2BGR);
            }
        } else if (src8.channels() == 4) {
            if (fromCamera)
                cv::cvtColor(src8, bgr, cv::COLOR_BGRA2BGR);
            else
                cv::cvtColor(src8, bgr, cv::COLOR_RGBA2BGR);
        } else {
            return;
        }

        cv::Mat gray;
        cv::cvtColor(bgr, gray, cv::COLOR_BGR2GRAY);

        std::vector<cv::Point> points;
        cv::Mat straight;
        std::string decoded;

        bool ok = qrDetector.detectAndDecode(
            gray,
            points,
            straight,
            &decoded);

        if (!decoded.empty()) {
            if (!points.empty()) {
                std::vector<std::vector<cv::Point>> polys;
                polys.push_back(points);

                cv::polylines(
                    bgr,
                    polys,
                    true,
                    cv::Scalar(0, 255, 0),
                    2);
            }

            QString text = decodedToQString(decoded);

            if (fromCamera) {
                if (text != lastCameraText) {
                    lastCameraText = text;
                    resultEdit->append(
                        QString("[%1] camera: %2")
                            .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                            .arg(text));
                }
            } else {
                resultEdit->append(
                    QString("[%1] image: %2")
                        .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                        .arg(text));
            }
        } else {
            if (!fromCamera) {
                resultEdit->append("No QR code detected.");
            }
        }

        Q_UNUSED(ok);

        cv::Mat rgb;
        cv::cvtColor(bgr, rgb, cv::COLOR_BGR2RGB);

        QImage img(
            rgb.data,
            rgb.cols,
            rgb.rows,
            static_cast<int>(rgb.step),
            QImage::Format_RGB888);

        QPixmap pix = QPixmap::fromImage(img.copy());

        QSize target = imageLabel->size();

        if (target.width() < 50 || target.height() < 50)
            target = QSize(640, 480);

        imageLabel->setPixmap(
            pix.scaled(
                target,
                Qt::KeepAspectRatio,
                Qt::SmoothTransformation));
    }
};

int main(int argc, char **argv)
{
    QApplication app(argc, argv);

    MainWindow w;
    w.resize(1000, 700);
    w.show();

    return app.exec();
}