#include "EscaperBrain.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kEarthM = 6371000.0;
double rad(double d) { return d * kPi / 180; }
double deg(double r) { return r * 180 / kPi; }
double dist(Point a, Point b) { return std::hypot(a.east - b.east, a.north - b.north); }
double headingTo(Point a, Point b) {
    double h = deg(std::atan2(b.east - a.east, b.north - a.north));
    return h < 0 ? h + 360 : h;
}
// A point `m` metres past `to`, on the line coming from `from`.
Point beyond(Point from, Point to, double m) {
    double d = (std::max)(dist(from, to), 0.01);
    return {to.east + (to.east - from.east) / d * m, to.north + (to.north - from.north) / d * m};
}
// Shortest distance from p to the straight line a-b.
double distToPath(Point p, Point a, Point b) {
    double dx = b.east - a.east, dy = b.north - a.north, len2 = dx * dx + dy * dy;
    double t = len2 > 0 ? ((p.east - a.east) * dx + (p.north - a.north) * dy) / len2 : 0;
    t = (std::min)(1.0, (std::max)(0.0, t));
    return dist(p, {a.east + t * dx, a.north + t * dy});
}
}  // namespace

const char* stateName(State s) {
    switch (s) {
        case State::Wait: return "WAIT";
        case State::MoveAway: return "MOVE AWAY";
        case State::Hide: return "HIDE";
        case State::TimeUp: return "TIME IS UP (you win)";
        case State::Hit: return "HIT (you lose)";
    }
    return "?";
}

Point EscaperBrain::toMetres(double lat, double lon) const {
    return {rad(lon - cfg_.originLon) * kEarthM * std::cos(rad(cfg_.originLat)),
            rad(lat - cfg_.originLat) * kEarthM};
}

void EscaperBrain::toLatLon(Point p, double& lat, double& lon) const {
    lat = cfg_.originLat + deg(p.north / kEarthM);
    lon = cfg_.originLon + deg(p.east / (kEarthM * std::cos(rad(cfg_.originLat))));
}

bool EscaperBrain::isInside(Point p) const {
    return p.east >= cfg_.minEast && p.east <= cfg_.maxEast &&
           p.north >= cfg_.minNorth && p.north <= cfg_.maxNorth;
}

// Is there an obstacle between us and the place we last saw the Shooter?
bool EscaperBrain::isCovered(Point me) const {
    for (const Obstacle& o : cfg_.obstacles)
        if (distToPath(o.centre, threat_, me) < o.radiusM) return true;
    return false;
}

void EscaperBrain::start(double nowS) {
    Config keep = cfg_;
    *this = EscaperBrain(keep);
    startS_ = nowS;
}

void EscaperBrain::onEye(const Eye& eye, double nowS) {
    eye_ = eye;
    lastEyeS_ = nowS;
    newEye_ = true;
    seenInARow_ = eye.seen ? seenInARow_ + 1 : 0;
}

void EscaperBrain::onHit() {
    if (state_ != State::TimeUp) state_ = State::Hit;
}

// Choose the best place to hide from threat_.
void EscaperBrain::planEscape(Point me, double nowS) {
    plannedFor_ = threat_;
    progressS_ = nowS;
    bestDist_ = 1e9;

    double bestScore = 1e9;
    for (const Obstacle& o : cfg_.obstacles) {
        Point spot = beyond(threat_, o.centre, o.radiusM + cfg_.behindM);
        if (!isInside(spot)) continue;
        if (haveBadSpot_ && dist(spot, badSpot_) < 2) continue;
        bool blocked = false;
        for (const Obstacle& other : cfg_.obstacles)
            blocked = blocked || dist(spot, other.centre) < other.radiusM + 0.5;
        if (blocked) continue;
        // Near is good. Walking past the Shooter is bad.
        double score = dist(me, spot) + 4 * (std::max)(0.0, 8 - distToPath(threat_, me, spot));
        if (score < bestScore) { bestScore = score; goal_ = spot; }
    }
    if (bestScore < 1e9) return;

    // No hiding place: run straight away, but stay inside the site.
    goal_ = beyond(threat_, me, 10);
    goal_.east = (std::min)(cfg_.maxEast, (std::max)(cfg_.minEast, goal_.east));
    goal_.north = (std::min)(cfg_.maxNorth, (std::max)(cfg_.minNorth, goal_.north));
}

Command EscaperBrain::update(const Pose& pose, double nowS) {
    Command cmd;
    cmd.lookHeadingDeg = pose.headingDeg;
    if (state_ != State::Hit && nowS - startS_ >= cfg_.runSeconds) state_ = State::TimeUp;
    cmd.state = state_;
    if (state_ == State::Hit || state_ == State::TimeUp) return cmd;

    const Point me = toMetres(pose.lat, pose.lon);
    const bool fresh = nowS - lastEyeS_ <= cfg_.eyeTimeoutS;
    const bool seen = fresh && eye_.seen && seenInARow_ >= cfg_.framesToBelieve;

    if (seen && newEye_) {
        // Where is the Shooter? Our position + our heading + what the eyes say.
        double a = rad(pose.headingDeg + eye_.bearingDeg);
        threat_ = {me.east + eye_.rangeM * std::sin(a), me.north + eye_.rangeM * std::cos(a)};
        if (state_ != State::MoveAway) {
            haveBadSpot_ = false;
            state_ = State::MoveAway;
            planEscape(me, nowS);
        } else if (dist(threat_, plannedFor_) > 3) {
            planEscape(me, nowS);  // the Shooter moved, so make a new plan
        }
    }
    newEye_ = false;

    // Look left, middle, right, middle ... around a direction.
    const int step = static_cast<int>((nowS - startS_) / cfg_.lookEveryS) % 4;
    const double side = step == 0 ? -60 : step == 2 ? 60 : 0;

    if (state_ == State::MoveAway) {
        double d = dist(me, goal_);
        if (d < bestDist_ - 0.3) { bestDist_ = d; progressS_ = nowS; }
        if (d <= cfg_.arriveM) {
            // Not seeing the Shooter is not enough (we were facing away):
            // an obstacle must really be between us.
            if (!seen && isCovered(me)) state_ = State::Hide;
            else if (nowS - progressS_ > 1) planEscape(me, nowS);
        } else if (nowS - progressS_ > cfg_.stuckS) {
            haveBadSpot_ = true;
            badSpot_ = goal_;
            planEscape(me, nowS);
        }
    }

    cmd.state = state_;
    if (state_ == State::MoveAway) {
        cmd.walk = dist(me, goal_) > cfg_.arriveM;
        toLatLon(goal_, cmd.lat, cmd.lon);
        cmd.lookHeadingDeg = headingTo(me, threat_);
    } else if (state_ == State::Hide) {
        cmd.lookHeadingDeg = std::fmod(headingTo(me, threat_) + side + 360, 360);
    } else if (!cfg_.patrol.empty()) {
        if (dist(me, cfg_.patrol[patrolIndex_]) <= cfg_.arriveM)
            patrolIndex_ = (patrolIndex_ + 1) % cfg_.patrol.size();
        cmd.walk = true;
        toLatLon(cfg_.patrol[patrolIndex_], cmd.lat, cmd.lon);
    } else {
        cmd.lookHeadingDeg = 90.0 * step;  // stand still and look all around
    }
    return cmd;
}
