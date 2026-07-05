#pragma once
#include <vector>
#include <cmath>
#include <cassert>

// ---------------------------------------------------------------------------
// This file is a straight port of the logic in ZoomSensCalc.cpp.
// No behavior changes were made to the math itself, only:
//   - wrapped in a namespace so it can be dropped into a GUI cleanly
//   - fixed a missing return in the (impossible-in-practice, but UB) case
//     where dotTowardAngle's if/else-if both fail (startingAngle can only
//     be <, >, or == targetAngle, so this is purely defensive)
// ---------------------------------------------------------------------------

namespace zoomsens {

constexpr float twoPiRadians = 6.283185482f;

struct ClosestDotsToAngle {
    float closestLeftDot;
    float closestRightDot;
    explicit ClosestDotsToAngle(float l, float r) : closestLeftDot(l), closestRightDot(r) {
        assert(l >= r);
    }
};

struct ZoomSensManipResult {
    float ZoomSensitivityValue; // value to set in MCC settings menu
    int DotsToFirstAngle;
    int SecondAngleExtraDots;
};

// Find the increment in radians when we move one dot with a particular sensitivity
inline float viewAngleIncrementFinder(float mainSens) {
    constexpr float c1 = 0.02222222276f;
    constexpr float c2 = 3.141592741f;
    constexpr float c3 = 180.f;
    mainSens *= c1;
    mainSens *= c2;
    mainSens /= c3;
    return mainSens;
}

// Find the two angles between which our target angle is
inline ClosestDotsToAngle dotTowardAngle(
    float viewAngleIncrement,
    float startingAngle,
    float targetAngle
) noexcept {
    if (startingAngle == targetAngle)
        return ClosestDotsToAngle(targetAngle, targetAngle);

    if (startingAngle < targetAngle) {
        for (; startingAngle < targetAngle; startingAngle += viewAngleIncrement) {}
        if (startingAngle == targetAngle) return ClosestDotsToAngle(targetAngle, targetAngle);
        return ClosestDotsToAngle(startingAngle, startingAngle - viewAngleIncrement);
    } else if (startingAngle > targetAngle) {
        for (; startingAngle > targetAngle; startingAngle -= viewAngleIncrement) {}
        if (startingAngle == targetAngle) return ClosestDotsToAngle(targetAngle, targetAngle);
        return ClosestDotsToAngle(startingAngle + viewAngleIncrement, startingAngle);
    }
    // Unreachable: covered by == / < / > above. Kept only to satisfy the
    // compiler's control-flow analysis without changing behavior.
    return ClosestDotsToAngle(targetAngle, targetAngle);
}

// Find the view angle after doing the specified number of clockwise turns
inline float angleAfterTurns(
    float viewAngleIncrement,
    float startingAngle,
    int counterClockwiseTurns
) noexcept {
    while (counterClockwiseTurns > 0) {
        startingAngle += viewAngleIncrement;
        if (startingAngle > twoPiRadians) {
            counterClockwiseTurns--;
            startingAngle -= twoPiRadians;
        }
    }
    while (counterClockwiseTurns < 0) {
        startingAngle -= viewAngleIncrement;
        if (startingAngle < 0) {
            counterClockwiseTurns++;
            startingAngle += twoPiRadians;
        }
    }
    return startingAngle;
}

inline std::vector<ZoomSensManipResult> calcZoomSensManip(
    float viewAngleIncrement,
    float startingAngle,
    float targetAngle1,
    float targetAngle2,
    float zoomFactor,
    int cCTurnsFor1,
    int totalCCTurnsFor2,
    int maxDots
) {
    ClosestDotsToAngle x1x2 = dotTowardAngle(viewAngleIncrement, angleAfterTurns(viewAngleIncrement, startingAngle, cCTurnsFor1), targetAngle1);
    ClosestDotsToAngle p1p2 = dotTowardAngle(viewAngleIncrement, angleAfterTurns(viewAngleIncrement, startingAngle, totalCCTurnsFor2), targetAngle2);

    std::vector<ZoomSensManipResult> out = {};

    float eq1delta1 = targetAngle1 - x1x2.closestRightDot;
    float eq2delta1 = targetAngle2 - p1p2.closestRightDot;
    float eq1delta2 = targetAngle1 - x1x2.closestLeftDot;
    float eq2delta2 = targetAngle2 - p1p2.closestLeftDot;

    float eq2delta1C = targetAngle2 - p1p2.closestRightDot;
    float eq2delta2C = targetAngle2 - p1p2.closestLeftDot;
    float y = 0.0f;
    int b = 0;
    float bCheck = 0.0f;

    // NOTE: the original CLI tool calls the unqualified `abs()` here, which
    // (because only <cassert>/<cstdlib> and not <cmath>'s abs-for-float was
    // pulled into scope at that call site) resolves to the integer abs(int)
    // overload rather than a floating-point one. `b - bCheck` is a float,
    // so it gets implicitly truncated to int (toward zero) before abs() is
    // applied. Since b is itself int(eq2delta1/y), this truncation means
    // the "is b truly an integer?" check is satisfied far more often than
    // a correct floating-point comparison would allow. This is preserved
    // here (via the intAbs helper) so the GUI produces bit-for-bit the same
    // manipulation list as the original ZoomSensCalc.cpp.
    auto intAbs = [](float f) -> int {
        int truncated = static_cast<int>(f);
        return truncated < 0 ? -truncated : truncated;
    };

    for (short i = 0; i <= maxDots; i++) {
        for (short j = 0; j <= maxDots; j++) {
            for (short a = 1; a <= maxDots; a++) {
                y = eq1delta1 / a;
                b = static_cast<int>(eq2delta1 / y);
                bCheck = eq2delta1 / y;
                if (intAbs(b - bCheck) <= 0.001f && std::abs(b - a) <= maxDots) {
                    out.push_back(ZoomSensManipResult{ y / (viewAngleIncrement / zoomFactor), a, b - a });
                }
                b = static_cast<int>(eq2delta2 / y);
                bCheck = eq2delta2 / y;
                if (intAbs(b - bCheck) <= 0.001f && std::abs(b - a) <= maxDots) {
                    out.push_back(ZoomSensManipResult{ y / (viewAngleIncrement / zoomFactor), a, b - a });
                }
            }
            for (short a = -1; a >= -maxDots; a--) {
                y = eq1delta2 / a;
                b = static_cast<int>(eq2delta2 / y);
                bCheck = eq2delta2 / y;
                if (intAbs(b - bCheck) <= 0.001f && std::abs(b - a) <= maxDots) {
                    out.push_back(ZoomSensManipResult{ y / (viewAngleIncrement / zoomFactor), a, b - a });
                }
                b = static_cast<int>(eq2delta1 / y);
                bCheck = eq2delta1 / y;
                if (intAbs(b - bCheck) <= 0.001f && std::abs(b - a) <= maxDots) {
                    out.push_back(ZoomSensManipResult{ y / (viewAngleIncrement / zoomFactor), a, b - a });
                }
            }
            eq2delta1 += viewAngleIncrement;
            eq2delta2 -= viewAngleIncrement;
        }
        eq1delta1 += viewAngleIncrement;
        eq1delta2 -= viewAngleIncrement;
        eq2delta1 = eq2delta1C;
        eq2delta2 = eq2delta2C;
    }
    return out;
}

} // namespace zoomsens
