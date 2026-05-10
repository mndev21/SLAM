/**
* This file is part of ORB-SLAM3.
*
* Example runner for monocular SLAM from a video file.
*/

#include<iostream>
#include<algorithm>
#include<chrono>
#include<cstdlib>
#include<vector>

#include<opencv2/core/core.hpp>
#include<opencv2/imgproc/imgproc.hpp>
#include<opencv2/videoio/videoio.hpp>

#include<System.h>

using namespace std;

string TrackingStateName(int state)
{
    switch(state)
    {
        case -1:
            return "SYSTEM_NOT_READY";
        case 0:
            return "NO_IMAGES_YET";
        case 1:
            return "NOT_INITIALIZED";
        case 2:
            return "OK";
        case 3:
            return "RECENTLY_LOST";
        case 4:
            return "LOST";
        case 5:
            return "OK_KLT";
        default:
            return "UNKNOWN";
    }
}

int main(int argc, char **argv)
{
    if(argc < 4)
    {
        cerr << endl << "Usage: ./mono_video path_to_vocabulary path_to_settings path_to_video [max_width] [--no-viewer] [--start-frame N] [--max-frames N]" << endl;
        return 1;
    }

    int maxWidth = 0;
    int startFrame = 0;
    int maxFramesToProcess = 0;
    bool useViewer = true;
    for(int i = 4; i < argc; i++)
    {
        string arg(argv[i]);
        if(arg == "--no-viewer")
            useViewer = false;
        else if(arg == "--start-frame" && i + 1 < argc)
            startFrame = atoi(argv[++i]);
        else if(arg == "--max-frames" && i + 1 < argc)
            maxFramesToProcess = atoi(argv[++i]);
        else
            maxWidth = atoi(argv[i]);
    }

    cv::VideoCapture cap(argv[3]);
    if(!cap.isOpened())
    {
        cerr << endl << "Failed to open video at: " << argv[3] << endl;
        return 1;
    }

    double fps = cap.get(cv::CAP_PROP_FPS);
    if(fps <= 0.0 || fps != fps)
        fps = 30.0;

    int nFrames = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_COUNT));
    if(nFrames <= 0)
        nFrames = 0;
    if(startFrame > 0)
        cap.set(cv::CAP_PROP_POS_FRAMES, startFrame);

    ORB_SLAM3::System SLAM(argv[1], argv[2], ORB_SLAM3::System::MONOCULAR, useViewer);
    float imageScale = SLAM.GetImageScale();

    vector<float> vTimesTrack;
    if(nFrames > 0)
        vTimesTrack.reserve(nFrames);

    cout << endl << "-------" << endl;
    cout << "Start processing video ..." << endl;
    cout << "Video: " << argv[3] << endl;
    cout << "FPS: " << fps << endl;
    cout << "Viewer: " << (useViewer ? "on" : "off") << endl;
    if(maxWidth > 0)
        cout << "Max width: " << maxWidth << endl;
    if(startFrame > 0)
        cout << "Start frame: " << startFrame << endl;
    if(maxFramesToProcess > 0)
        cout << "Max frames to process: " << maxFramesToProcess << endl;
    if(nFrames > 0)
        cout << "Frames: " << nFrames << endl;
    cout << endl;

    cv::Mat im;
    int frameId = 0;
    int nOK = 0;
    int nRecentlyLost = 0;
    int nLost = 0;
    int nNotInitialized = 0;
    int processedFrames = 0;
    while(true)
    {
        if(maxFramesToProcess > 0 && processedFrames >= maxFramesToProcess)
            break;

        if(!cap.read(im))
            break;

        if(im.empty())
        {
            cerr << endl << "Empty frame at index: " << frameId << endl;
            break;
        }

        if(im.channels() == 4)
            cv::cvtColor(im, im, cv::COLOR_BGRA2BGR);

        if(maxWidth > 0 && im.cols > maxWidth)
        {
            double resizeScale = static_cast<double>(maxWidth) / im.cols;
            cv::resize(im, im, cv::Size(), resizeScale, resizeScale);
        }

        if(imageScale != 1.f)
        {
            int width = im.cols * imageScale;
            int height = im.rows * imageScale;
            cv::resize(im, im, cv::Size(width, height));
        }

        double tframe = static_cast<double>(startFrame + frameId) / fps;

#ifdef COMPILEDWITHC11
        std::chrono::steady_clock::time_point t1 = std::chrono::steady_clock::now();
#else
        std::chrono::monotonic_clock::time_point t1 = std::chrono::monotonic_clock::now();
#endif

        SLAM.TrackMonocular(im, tframe);
        int trackingState = SLAM.GetTrackingState();
        if(trackingState == 2 || trackingState == 5)
            nOK++;
        else if(trackingState == 3)
            nRecentlyLost++;
        else if(trackingState == 4)
            nLost++;
        else if(trackingState == 1)
            nNotInitialized++;

#ifdef COMPILEDWITHC11
        std::chrono::steady_clock::time_point t2 = std::chrono::steady_clock::now();
#else
        std::chrono::monotonic_clock::time_point t2 = std::chrono::monotonic_clock::now();
#endif

        double ttrack = std::chrono::duration_cast<std::chrono::duration<double> >(t2 - t1).count();
        vTimesTrack.push_back(ttrack);

        double framePeriod = 1.0 / fps;
        if(ttrack < framePeriod)
            usleep((framePeriod - ttrack) * 1e6);

        frameId++;
        processedFrames++;
        if(frameId % 30 == 0)
            cout << "Processed frames: " << processedFrames << " state: " << TrackingStateName(trackingState) << endl;
    }

    SLAM.Shutdown();

    if(!vTimesTrack.empty())
    {
        sort(vTimesTrack.begin(), vTimesTrack.end());
        float totalTime = 0;
        for(size_t i = 0; i < vTimesTrack.size(); i++)
            totalTime += vTimesTrack[i];

        cout << "-------" << endl << endl;
        cout << "processed frames: " << vTimesTrack.size() << endl;
        cout << "tracking OK frames: " << nOK << endl;
        cout << "recently lost frames: " << nRecentlyLost << endl;
        cout << "lost frames: " << nLost << endl;
        cout << "not initialized frames: " << nNotInitialized << endl;
        cout << "median tracking time: " << vTimesTrack[vTimesTrack.size() / 2] << endl;
        cout << "mean tracking time: " << totalTime / vTimesTrack.size() << endl;
    }

    SLAM.SaveKeyFrameTrajectoryTUM("KeyFrameTrajectory.txt");

    return 0;
}
