// Tests the brain with a pretend body and a pretend Shooter. Mac only; not part of the plugin.
//   clang++ -std=c++17 plugin/test_brain.cpp plugin/EscaperBrain.cpp -o test_brain && ./test_brain
#include "EscaperBrain.h"
#include <cmath>
#include <cstdio>

static int failures = 0;
static void check(bool ok, const char* what) {
    std::printf("  %s  %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) ++failures;
}

struct World {
    Config cfg;
    EscaperBrain brain{cfg};
    Point me{0, -4};
    double heading = 0, now = 0;
    Command cmd;
    State last = State::Wait;
    bool leftSite = false, quiet = false;

    World() { brain.start(0); }

    // Live for some seconds. If shooter is given, the eyes see it there.
    void live(double seconds, const Point* shooter) {
        for (int i = 0; i < seconds * 10; ++i) {
            now += 0.1;
            Eye eye;
            if (shooter) {
                double de = shooter->east - me.east, dn = shooter->north - me.north;
                eye = {true, std::atan2(de, dn) * 180 / 3.14159265 - heading, std::hypot(de, dn)};
            }
            brain.onEye(eye, now);
            Pose pose;
            brain.toLatLon(me, pose.lat, pose.lon);
            pose.headingDeg = heading;
            cmd = brain.update(pose, now);
            if (cmd.state != last) {
                if (!quiet) std::printf("  %5.1f s  %s -> %s\n", now, stateName(last), stateName(cmd.state));
                last = cmd.state;
            }
            if (cmd.walk) {  // walk 1.4 m each second
                Point g = brain.toMetres(cmd.lat, cmd.lon);
                double de = g.east - me.east, dn = g.north - me.north, d = std::hypot(de, dn);
                double s = std::fmin(0.14, d);
                if (d > 0) { me.east += de / d * s; me.north += dn / d * s; }
                heading = std::atan2(de, dn) * 180 / 3.14159265;
            } else {
                heading = cmd.lookHeadingDeg;
            }
            leftSite = leftSite || std::fabs(me.east) > 20.01 || std::fabs(me.north) > 20.01;
        }
    }
};

int main() {
    std::printf("Story 1: seen, lost, seen again, time runs out\n");
    World w;
    w.live(5, nullptr);
    check(w.cmd.state == State::Wait, "nobody there: wait");
    Point shooter{0, 18};
    w.live(1, &shooter);
    check(w.cmd.state == State::MoveAway, "Shooter seen: move away");
    w.live(30, nullptr);
    check(w.cmd.state == State::Hide, "behind an obstacle: hide");
    Point before = w.me, second{w.me.east + 6, w.me.north - 6};
    w.live(1, &second);
    check(w.cmd.state == State::MoveAway, "seen again: move away");
    w.live(40, nullptr);
    check(w.cmd.state == State::Hide, "hide again");
    check(std::hypot(w.me.east - before.east, w.me.north - before.north) > 2, "in a different place");
    w.live(300, nullptr);
    check(w.cmd.state == State::TimeUp, "5 minutes over: win");
    check(!w.leftSite, "never left the site");

    std::printf("Story 2: hit by the Shooter\n");
    World h;
    h.brain.onHit();
    h.live(1, nullptr);
    check(h.cmd.state == State::Hit, "hit: run ends");

    std::printf("Story 3: one wrong picture from the eyes\n");
    World g;
    g.live(0.1, &shooter);
    g.live(1, nullptr);
    check(g.cmd.state == State::Wait, "a single flicker is ignored");

    std::printf("Story 4: Shooter seen from every side\n");
    bool allHide = true, stayed = true;
    for (int a = 0; a < 360; a += 10) for (int r = 4; r <= 18; r += 2) {
        World t;
        t.quiet = true;
        Point s{t.me.east + r * std::sin(a / 57.2958), t.me.north + r * std::cos(a / 57.2958)};
        t.live(1, &s);
        t.live(60, nullptr);
        allHide = allHide && t.cmd.state == State::Hide;
        stayed = stayed && !t.leftSite;
    }
    check(allHide, "always finds a hiding place");
    check(stayed, "always stays inside the site");

    if (failures) std::printf("\n%d TEST(S) FAILED\n", failures);
    else std::printf("\nALL TESTS PASSED\n");
    return failures;
}
