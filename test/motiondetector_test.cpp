#include <cassert>
#include "motiondetector.hpp"

int main()
{
    MotionDetector detector;
    CSISample frame{};
    frame.buffLength = 6;
    frame.invalidFirstWord = true;
    frame.channel = 1;
    assert(!detector.process(frame).ready);

    frame.iqData[0] = 100; // Ignored invalid word.
    frame.iqData[4] = -3;
    frame.iqData[5] = 4;
    const auto boundary = detector.process(frame);
    assert(boundary.ready && boundary.score == 5 && !boundary.triggered);
    for (int i = 0; i < 4; ++i) {
        frame.iqData[4] = i % 2 ? 0 : -20;
        assert(detector.process(frame).triggered == (i == 2));
    }
    assert(!detector.process(frame).triggered);
    frame.channel = 6;
    assert(!detector.process(frame).ready);
    frame.buffLength = 8;
    assert(!detector.process(frame).ready);
    frame.buffLength = 4;
    assert(!detector.process(frame).ready);
}
