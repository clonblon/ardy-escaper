// The Escaper's brain. Plain C++: no N8RO code, so it runs on Mac and Windows.
// It decides only from its own eyes (OpenCV) and its own position.
#pragma once
#include "Config.h"

enum class State { Wait, MoveAway, Hide, TimeUp, Hit };
const char* stateName(State s);

// One message from vision/detect.py
struct Eye { bool seen = false; double bearingDeg = 0, rangeM = 0; };

// Our own ARDY. headingDeg: 0 = north, 90 = east.
struct Pose { double lat = 0, lon = 0, headingDeg = 0; };

// What the body should do now.
struct Command {
    State state = State::Wait;
    bool walk = false;         // true: walk to lat, lon. false: stand and look
    double lat = 0, lon = 0;
    double lookHeadingDeg = 0; // where to look when standing
};

class EscaperBrain {
public:
    explicit EscaperBrain(Config config = {}) : cfg_(config) {}

    void start(double nowS);                    // game/control "start"
    void onEye(const Eye& eye, double nowS);    // each message from detect.py
    void onHit();                               // ardy/shooter/shot with hit=true
    Command update(const Pose& me, double nowS); // call about 10 times a second

    Point toMetres(double lat, double lon) const;
    void toLatLon(Point p, double& lat, double& lon) const;

private:
    void planEscape(Point me, double nowS);
    bool isCovered(Point me) const;
    bool isInside(Point p) const;

    Config cfg_;
    State state_ = State::Wait;
    double startS_ = 0, lastEyeS_ = -1e9;
    Eye eye_;
    bool newEye_ = false;
    int seenInARow_ = 0;
    Point threat_;             // where we last saw the Shooter
    Point plannedFor_;         // where the Shooter was when we made the plan
    Point goal_;
    bool haveBadSpot_ = false; // a place we could not reach
    Point badSpot_;
    double progressS_ = 0, bestDist_ = 1e9;
    size_t patrolIndex_ = 0;
};
