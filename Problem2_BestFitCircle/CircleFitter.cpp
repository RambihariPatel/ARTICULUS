#include "CircleFitter.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
    const double DUPLICATE_POINT_EPS_SQ = 1e-18;
    const double COLLINEARITY_RATIO_TOL = 1e-8;
    const double MAX_RADIUS_TO_SPREAD_RATIO = 1000.0;
    const int MAX_LM_ITERATIONS = 50;

    //! Remove exact or near-exact duplicate points and reject non-finite inputs.
    bool sanitizePoints(const std::vector<Geometry::Point2D>& input,
                        std::vector<Geometry::Point2D>& uniquePoints)
    {
        uniquePoints.clear();
        uniquePoints.reserve(input.size());

        for (std::size_t i = 0; i < input.size(); ++i) {
            if (!Geometry::isFinite(input[i].x) || !Geometry::isFinite(input[i].y)) {
                return false;
            }
            bool duplicate = false;
            for (std::size_t j = 0; j < uniquePoints.size(); ++j) {
                if (Geometry::distanceSquared(input[i], uniquePoints[j]) <= DUPLICATE_POINT_EPS_SQ) {
                    duplicate = true;
                    break;
                }
            }
            if (!duplicate) {
                uniquePoints.push_back(input[i]);
            }
        }
        return true;
    }

    //! Evaluate the geometric least-squares objective E(cx, cy, r) = sum_i (dist(p_i, c) - r)^2.
    double computeGeometricObjective(const std::vector<Geometry::Point2D>& pts,
                                     double cx, double cy, double r)
    {
        double sumSq = 0.0;
        for (std::size_t i = 0; i < pts.size(); ++i) {
            const double dx = pts[i].x - cx;
            const double dy = pts[i].y - cy;
            const double resid = std::sqrt(dx * dx + dy * dy) - r;
            sumSq += resid * resid;
        }
        return sumSq;
    }
}

CircleFitResult CircleFitter::fit(const std::vector<Geometry::Point2D>& points)
{
    CircleFitResult result;

    std::vector<Geometry::Point2D> pts;
    if (!sanitizePoints(points, pts)) {
        result.status = CircleFitStatus::NumericalInstability;
        result.message = "Input contains non-finite coordinates.";
        return result;
    }

    if (pts.size() < 3) {
        result.status = CircleFitStatus::InsufficientPoints;
        result.message = "At least 3 distinct points are required to fit a circle.";
        return result;
    }

    const double n = static_cast<double>(pts.size());

    // -------------------------------------------------------------------------
    // Stage 1: Centroid-centered Algebraic Least-Squares (Kasa Fit)
    // -------------------------------------------------------------------------
    double meanX = 0.0;
    double meanY = 0.0;
    for (std::size_t i = 0; i < pts.size(); ++i) {
        meanX += pts[i].x;
        meanY += pts[i].y;
    }
    meanX /= n;
    meanY /= n;

    double suu = 0.0;
    double suv = 0.0;
    double svv = 0.0;
    double suuu = 0.0;
    double svvv = 0.0;
    double suuv = 0.0;
    double suvv = 0.0;

    for (std::size_t i = 0; i < pts.size(); ++i) {
        const double u = pts[i].x - meanX;
        const double v = pts[i].y - meanY;
        const double uu = u * u;
        const double vv = v * v;

        suu += uu;
        suv += u * v;
        svv += vv;
        suuu += uu * u;
        svvv += vv * v;
        suuv += uu * v;
        suvv += u * vv;
    }

    const double trace = suu + svv;
    if (trace <= Geometry::EPSILON) {
        result.status = CircleFitStatus::CollinearOrDegenerate;
        result.message = "Selected points are coincident.";
        return result;
    }

    // Scale-invariant collinearity test: det(Cov) / trace(Cov)^2 == 0 iff all points are collinear.
    const double detCov = suu * svv - suv * suv;
    if (detCov <= COLLINEARITY_RATIO_TOL * trace * trace) {
        result.status = CircleFitStatus::CollinearOrDegenerate;
        result.message = "Selected points are collinear (or nearly collinear); no unique circle exists.";
        return result;
    }

    const double matA[2][2] = {
        { suu, suv },
        { suv, svv }
    };
    const double rhsB[2] = {
        0.5 * (suuu + suvv),
        0.5 * (svvv + suuv)
    };

    double ucVc[2] = { 0.0, 0.0 };
    if (!Geometry::solveLinearSystem2x2(matA, rhsB, ucVc, 1e-12)) {
        result.status = CircleFitStatus::CollinearOrDegenerate;
        result.message = "Normal equations are ill-conditioned; points are nearly collinear.";
        return result;
    }

    const double radiusSq = ucVc[0] * ucVc[0] + ucVc[1] * ucVc[1] + (trace / n);
    if (!Geometry::isFinite(radiusSq) || radiusSq <= Geometry::EPSILON) {
        result.status = CircleFitStatus::NumericalInstability;
        result.message = "Computed circle radius is non-positive or non-finite.";
        return result;
    }

    double cx = meanX + ucVc[0];
    double cy = meanY + ucVc[1];
    double r = std::sqrt(radiusSq);

    const double dataSpread = std::sqrt(trace / n);
    const double maxReasonableRadius = MAX_RADIUS_TO_SPREAD_RATIO * dataSpread;
    if (r > maxReasonableRadius) {
        result.status = CircleFitStatus::CollinearOrDegenerate;
        result.message = "Fitted radius diverges; selected points are nearly collinear.";
        return result;
    }

    // -------------------------------------------------------------------------
    // Stage 2: Geometric Refinement via Levenberg-Marquardt
    // -------------------------------------------------------------------------
    double currentError = computeGeometricObjective(pts, cx, cy, r);
    double lambda = 1e-3;
    int iterations = 0;

    for (int iter = 0; iter < MAX_LM_ITERATIONS; ++iter) {
        if (currentError <= 1e-24) {
            break;
        }

        double H[3][3] = {
            { 0.0, 0.0, 0.0 },
            { 0.0, 0.0, 0.0 },
            { 0.0, 0.0, 0.0 }
        };
        double g[3] = { 0.0, 0.0, 0.0 };

        for (std::size_t i = 0; i < pts.size(); ++i) {
            const double dx = pts[i].x - cx;
            const double dy = pts[i].y - cy;
            const double dist = std::sqrt(dx * dx + dy * dy);
            if (dist <= 1e-12) {
                continue;
            }

            const double resid = dist - r;
            const double j0 = -dx / dist;
            const double j1 = -dy / dist;
            const double j2 = -1.0;

            H[0][0] += j0 * j0;
            H[0][1] += j0 * j1;
            H[0][2] += j0 * j2;
            H[1][1] += j1 * j1;
            H[1][2] += j1 * j2;
            H[2][2] += j2 * j2;

            g[0] += j0 * resid;
            g[1] += j1 * resid;
            g[2] += j2 * resid;
        }

        H[1][0] = H[0][1];
        H[2][0] = H[0][2];
        H[2][1] = H[1][2];

        double dampedH[3][3];
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                dampedH[row][col] = H[row][col];
            }
            const double diagScale = (std::max)(H[row][row], 1.0);
            dampedH[row][row] += lambda * diagScale;
        }

        const double negG[3] = { -g[0], -g[1], -g[2] };
        double step[3] = { 0.0, 0.0, 0.0 };

        if (!Geometry::solveLinearSystem3x3(dampedH, negG, step, 1e-14)) {
            lambda *= 10.0;
            if (lambda > 1e12) {
                break;
            }
            continue;
        }

        const double candCx = cx + step[0];
        const double candCy = cy + step[1];
        const double candR = r + step[2];

        if (Geometry::isFinite(candCx) && Geometry::isFinite(candCy) &&
            Geometry::isFinite(candR) && candR > Geometry::EPSILON &&
            candR <= maxReasonableRadius) {

            const double candError = computeGeometricObjective(pts, candCx, candCy, candR);
            if (candError < currentError) {
                const double improvement = currentError - candError;
                cx = candCx;
                cy = candCy;
                r = candR;
                currentError = candError;
                lambda = (std::max)(lambda * 0.3, 1e-12);
                ++iterations;

                const double stepNorm = std::sqrt(step[0] * step[0] + step[1] * step[1] + step[2] * step[2]);
                if (stepNorm <= 1e-10 * (1.0 + r) || improvement <= 1e-13 * (1.0 + currentError)) {
                    break;
                }
                continue;
            }
        }

        lambda *= 5.0;
        if (lambda > 1e12) {
            break;
        }
    }

    if (!Geometry::isFinite(cx) || !Geometry::isFinite(cy) || !Geometry::isFinite(r) || r <= Geometry::EPSILON) {
        result.status = CircleFitStatus::NumericalInstability;
        result.message = "Geometric refinement produced invalid circle parameters.";
        return result;
    }

    result.circle = Geometry::Circle2D(Geometry::Point2D(cx, cy), r, true);
    result.status = CircleFitStatus::Success;
    result.message = "Best-fit circle computed successfully.";
    result.rmsError = std::sqrt(currentError / n);
    result.lmIterations = iterations;
    return result;
}
