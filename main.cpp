#include <QApplication>
#include <QLabel>
#include <QImage>
#include <QPixmap>
#include <QWidget>
#include <QVBoxLayout>
#include <QTimer>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <opencv2/opencv.hpp>
#include <string>

#include "inspireface.h"
#include "herror.h"

// ---------------------------------------------------------
// HELPER: Convert OpenCV Mat to Qt QImage
// ---------------------------------------------------------
QImage matToQImage(const cv::Mat &mat) {
    if(mat.empty()) return QImage();
    if(mat.type() == CV_8UC3) {
        QImage image(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_RGB888);
        return image.rgbSwapped();
    }
    return QImage();
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    HFSetLogLevel(HF_LOG_DEBUG);

    // 1. RESOLVE MODEL PATH
    QString appDir = QCoreApplication::applicationDirPath();
    QString modelPathFull = appDir + "/models.tar";

    // 2. LAUNCH SDK
    QString nativePath = QDir::toNativeSeparators(modelPathFull);
    std::string sdkPath = nativePath.toStdString();

    HResult res_init = HFLaunchInspireFace(sdkPath.c_str());
    if (res_init != HSUCCEED) {
        qDebug() << "❌ SDK LAUNCH FAILED! Error Code:" << res_init;
        return -1;
    }

    // 3. SETUP WEBCAM (HIGH DEFINITION)
    cv::VideoCapture capture;
    capture.open(0);

    // --- FIX 1: SET HIGHER RESOLUTION ---
    // This makes the window bigger AND improves Age Detection accuracy
    capture.set(cv::CAP_PROP_FRAME_WIDTH, 1280);
    capture.set(cv::CAP_PROP_FRAME_HEIGHT, 720);

    if (!capture.isOpened()) {
        qDebug() << "❌ Error: Could not open webcam.";
        return -1;
    }
    qDebug() << "✅ Webcam opened in HD!";

    // 4. SETUP INSPIREFACE SESSION
    HFSession session = nullptr;
    HFSessionCustomParameter parameter = {0};
    parameter.enable_recognition = 0;
    parameter.enable_liveness = 0;
    parameter.enable_mask_detect = 0;
    parameter.enable_face_quality = 0;
    parameter.enable_face_attribute = 1; // Age & Gender

    long res = HFCreateInspireFaceSession(
        parameter,
        HF_DETECT_MODE_ALWAYS_DETECT,
        10,
        -1,
        -1,
        &session
        );

    if (res != HSUCCEED) {
        qDebug() << "❌ Failed to create session.";
        return -1;
    }

    // 5. GUI SETUP
    QWidget window;
    QVBoxLayout *layout = new QVBoxLayout(&window);
    layout->setContentsMargins(0, 0, 0, 0); // Remove white borders

    QLabel *imageLabel = new QLabel();
    imageLabel->setAlignment(Qt::AlignCenter);

    // --- FIX 2: ENABLE SCALING ---
    // This allows the video to stretch if you resize the window
    imageLabel->setScaledContents(true);
    imageLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);

    layout->addWidget(imageLabel);

    window.setWindowTitle("InspireFace: Age & Gender");
    window.resize(1280, 720); // Set default size to match camera
    window.show();

    // 6. MAIN LOOP
    QTimer *timer = new QTimer(&window);

    QObject::connect(timer, &QTimer::timeout, [&]() {
        cv::Mat frame;
        capture >> frame;
        if (frame.empty()) return;

        // Prepare Data for InspireFace
        HFImageStream stream = nullptr;
        HFImageData data = {0};
        data.data = frame.data;
        data.width = frame.cols;
        data.height = frame.rows;
        data.format = HF_STREAM_BGR;
        data.rotation = HF_CAMERA_ROTATION_0;

        HResult resStream = HFCreateImageStream(&data, &stream);

        if (resStream == HSUCCEED && stream != nullptr) {
            HFMultipleFaceData faces = {0};
            HResult resTrack = HFExecuteFaceTrack(session, stream, &faces);

            if (resTrack == HSUCCEED && faces.detectedNum > 0) {
                // Process Attributes
                HFMultipleFacePipelineProcess(session, stream, &faces, parameter);

                HFFaceAttributeResult attrResult = {0};
                HFGetFaceAttributeResult(session, &attrResult);

                for (int i = 0; i < faces.detectedNum; ++i) {
                    HFaceRect rect = faces.rects[i];

                    // Only draw if we have valid attribute data
                    if (i < attrResult.num) {
                        int gender = attrResult.gender[i];
                        int age = attrResult.ageBracket[i];

                        // --- DRAWING LOGIC ---
                        std::string label;
                        cv::Scalar color;

                        if (gender == 1) {
                            label = "MALE: " + std::to_string(age);
                            color = cv::Scalar(255, 105, 65); // Blue-ish
                        } else {
                            label = "FEMALE: " + std::to_string(age);
                            color = cv::Scalar(147, 20, 255); // Pink-ish
                        }

                        // Draw Box
                        cv::rectangle(frame, cv::Point(rect.x, rect.y),
                                      cv::Point(rect.x + rect.width, rect.y + rect.height),
                                      color, 3);

                        // Draw Background for Text (Makes it easier to read)
                        cv::Size textSize = cv::getTextSize(label, cv::FONT_HERSHEY_SIMPLEX, 0.8, 2, 0);
                        cv::rectangle(frame,
                                      cv::Point(rect.x, rect.y - textSize.height - 10),
                                      cv::Point(rect.x + textSize.width, rect.y),
                                      color, cv::FILLED);

                        // Draw Text
                        cv::putText(frame, label, cv::Point(rect.x, rect.y - 5),
                                    cv::FONT_HERSHEY_SIMPLEX, 0.8, cv::Scalar(255, 255, 255), 2);
                    }
                }
            }
            if (stream) HFReleaseImageStream(stream);
        }

        // Show Image
        // Use FromImage + Scaled to ensure it fits the window
        QPixmap pixmap = QPixmap::fromImage(matToQImage(frame));
        imageLabel->setPixmap(pixmap.scaled(imageLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    });

    timer->start(30);

    int ret = app.exec();

    if (session) HFReleaseInspireFaceSession(session);
    return ret;
}
