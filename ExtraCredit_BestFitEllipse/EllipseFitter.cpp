#include "EllipseFitter.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace
{
    const double DUPLICATE_POINT_EPS_SQ = 1e-18;
    const double COLLINEARITY_RATIO_TOL = 1e-8;
    const double MAX_AXIS_TO_SCALE_RATIO = 500.0;
    const double MAX_ASPECT_RATIO = 500.0;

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

    double computeRmsSampsonError(const std::vector<Geometry::Point2D>& normPts,
                                  double a, double b, double c,
                                  double d, double e, double f,
                                  double scale)
    {
        double sumSq = 0.0;
        for (std::size_t i = 0; i < normPts.size(); ++i) {
            const double u = normPts[i].x;
            const double v = normPts[i].y;
            const double val = a * u * u + b * u * v + c * v * v + d * u + e * v + f;
            const double gx = 2.0 * a * u + b * v + d;
            const double gy = b * u + 2.0 * c * v + e;
            const double gradNormSq = gx * gx + gy * gy;
            if (gradNormSq > 1e-24) {
                sumSq += (val * val) / gradNormSq;
            }
        }
        return scale * std::sqrt(sumSq / static_cast<double>(normPts.size()));
    }
}

EllipseFitResult EllipseFitter::fit(const std::vector<Geometry::Point2D>& points)
{
    EllipseFitResult result;

    std::vector<Geometry::Point2D> pts;
    if (!sanitizePoints(points, pts)) {
        result.status = EllipseFitStatus::NumericalInstability;
        result.message = "Input contains non-finite coordinates.";
        return result;
    }

    if (pts.size() < 5) {
        result.status = EllipseFitStatus::InsufficientPoints;
        result.message = "At least 5 distinct points are required to uniquely fit an ellipse.";
        return result;
    }

    const double n = static_cast<double>(pts.size());

    // -------------------------------------------------------------------------
    // Step 1: Isotropic Normalization (translate to centroid, scale by RMS radius)
    // -------------------------------------------------------------------------
    double meanX = 0.0;
    double meanY = 0.0;
    for (std::size_t i = 0; i < pts.size(); ++i) {
        meanX += pts[i].x;
        meanY += pts[i].y;
    }
    meanX /= n;
    meanY /= n;

    double sumSqDist = 0.0;
    for (std::size_t i = 0; i < pts.size(); ++i) {
        const double dx = pts[i].x - meanX;
        const double dy = pts[i].y - meanY;
        sumSqDist += dx * dx + dy * dy;
    }

    const double scale = std::sqrt(sumSqDist / n);
    if (!Geometry::isFinite(scale) || scale <= Geometry::EPSILON) {
        result.status = EllipseFitStatus::CollinearOrDegenerate;
        result.message = "Selected points are coincident.";
        return result;
    }

    std::vector<Geometry::Point2D> normPts(pts.size());
    double covUU = 0.0;
    double covUV = 0.0;
    double covVV = 0.0;

    for (std::size_t i = 0; i < pts.size(); ++i) {
        const double u = (pts[i].x - meanX) / scale;
        const double v = (pts[i].y - meanY) / scale;
        normPts[i] = Geometry::Point2D(u, v);
        covUU += u * u;
        covUV += u * v;
        covVV += v * v;
    }

    const double covTrace = covUU + covVV;
    const double covDet = covUU * covVV - covUV * covUV;
    if (covDet <= COLLINEARITY_RATIO_TOL * covTrace * covTrace) {
        result.status = EllipseFitStatus::CollinearOrDegenerate;
        result.message = "Selected points are collinear (or nearly collinear); cannot fit an ellipse.";
        return result;
    }

    // -------------------------------------------------------------------------
    // Step 2: Build Partitioned Scatter Matrices S1 = D1^T D1, S2 = D1^T D2, S3 = D2^T D2
    //         where D1 = [u^2, u*v, v^2] and D2 = [u, v, 1]
    // -------------------------------------------------------------------------
    double S1[3][3] = { { 0.0 } };
    double S2[3][3] = { { 0.0 } };
    double S3[3][3] = { { 0.0 } };

    for (std::size_t i = 0; i < normPts.size(); ++i) {
        const double u = normPts[i].x;
        const double v = normPts[i].y;
        const double d1[3] = { u * u, u * v, v * v };
        const double d2[3] = { u, v, 1.0 };

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                S1[r][c] += d1[r] * d1[c];
                S2[r][c] += d1[r] * d2[c];
                S3[r][c] += d2[r] * d2[c];
            }
        }
    }

    double S3inv[3][3];
    if (!Geometry::invertMatrix3x3(S3, S3inv, 1e-12)) {
        result.status = EllipseFitStatus::CollinearOrDegenerate;
        result.message = "Linear scatter block is singular; points are degenerate.";
        return result;
    }

    // T = -S3^{-1} * S2^T
    double T[3][3] = { { 0.0 } };
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            double sum = 0.0;
            for (int k = 0; k < 3; ++k) {
                sum += S3inv[r][k] * S2[c][k];
            }
            T[r][c] = -sum;
        }
    }

    // Reduced scatter matrix: Mred = S1 + S2 * T (3x3 symmetric positive semidefinite)
    double Mred[3][3] = { { 0.0 } };
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            double sum = S1[r][c];
            for (int k = 0; k < 3; ++k) {
                sum += S2[r][k] * T[k][c];
            }
            Mred[r][c] = sum;
        }
    }
    for (int r = 0; r < 3; ++r) {
        for (int c = r + 1; c < 3; ++c) {
            const double sym = 0.5 * (Mred[r][c] + Mred[c][r]);
            Mred[r][c] = sym;
            Mred[c][r] = sym;
        }
    }

    // -------------------------------------------------------------------------
    // Step 3: Form M = C1^{-1} * Mred and Solve 3x3 Constrained Eigensystem
    //         C1^{-1} = [[0, 0, 0.5], [0, -1, 0], [0.5, 0, 0]]
    // -------------------------------------------------------------------------
    double M[3][3];
    for (int c = 0; c < 3; ++c) {
        M[0][c] = 0.5 * Mred[2][c];
        M[1][c] = -Mred[1][c];
        M[2][c] = 0.5 * Mred[0][c];
    }

    // Characteristic polynomial det(lambda * I - M) = lambda^3 + a2*lambda^2 + a1*lambda + a0 = 0
    const double traceM = M[0][0] + M[1][1] + M[2][2];
    const double minor01 = M[0][0] * M[1][1] - M[0][1] * M[1][0];
    const double minor02 = M[0][0] * M[2][2] - M[0][2] * M[2][0];
    const double minor12 = M[1][1] * M[2][2] - M[1][2] * M[2][1];
    const double detM =
        M[0][0] * (M[1][1] * M[2][2] - M[1][2] * M[2][1]) -
        M[0][1] * (M[1][0] * M[2][2] - M[1][2] * M[2][0]) +
        M[0][2] * (M[1][0] * M[2][1] - M[1][1] * M[2][0]);

    double eigVals[3] = { 0.0, 0.0, 0.0 };
    const int numRoots = Geometry::solveMonicCubicRealRoots(-traceM, minor01 + minor02 + minor12, -detM, eigVals);

    bool foundEllipse = false;
    double bestObjective = (std::numeric_limits<double>::max)();
    double bestA1[3] = { 0.0, 0.0, 0.0 };

    for (int k = 0; k < numRoots; ++k) {
        const double lambda = eigVals[k];
        double shifted[3][3];
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                shifted[r][c] = M[r][c] - ((r == c) ? lambda : 0.0);
            }
        }

        double vec[3] = { 0.0, 0.0, 0.0 };
        if (!Geometry::computeNullspaceVector3x3(shifted, vec)) {
            continue;
        }

        const double ellipseCond = 4.0 * vec[0] * vec[2] - vec[1] * vec[1];
        if (ellipseCond <= 1e-12) {
            continue;
        }

        // Compute normalized algebraic error (a1^T * Mred * a1) / (4*a*c - b^2)
        double quadForm = 0.0;
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                quadForm += vec[r] * Mred[r][c] * vec[c];
            }
        }
        const double normalizedObj = quadForm / ellipseCond;

        if (!foundEllipse || normalizedObj < bestObjective) {
            foundEllipse = true;
            bestObjective = normalizedObj;
            bestA1[0] = vec[0];
            bestA1[1] = vec[1];
            bestA1[2] = vec[2];
        }
    }

    if (!foundEllipse) {
        result.status = EllipseFitStatus::NoRealEllipse;
        result.message = "No valid real ellipse eigenvector found for the selected point set.";
        return result;
    }

    // Recover linear conic coefficients a2 = T * a1
    double a2[3] = { 0.0, 0.0, 0.0 };
    for (int r = 0; r < 3; ++r) {
        a2[r] = T[r][0] * bestA1[0] + T[r][1] * bestA1[1] + T[r][2] * bestA1[2];
    }

    double a = bestA1[0];
    double b = bestA1[1];
    double c = bestA1[2];
    double d = a2[0];
    double e = a2[1];
    double f = a2[2];

    // Enforce positive definite quadratic form (a > 0, c > 0)
    if (a < 0.0) {
        a = -a;
        b = -b;
        c = -c;
        d = -d;
        e = -e;
        f = -f;
    }

    // -------------------------------------------------------------------------
    // Step 4: Extract Geometric Center, Semi-Axes, and Rotation Angle
    // -------------------------------------------------------------------------
    const double disc = 4.0 * a * c - b * b;
    if (!Geometry::isFinite(disc) || disc <= 1e-12) {
        result.status = EllipseFitStatus::NoRealEllipse;
        result.message = "Conic discriminant is non-positive (not an ellipse).";
        return result;
    }

    const double u0 = (b * e - 2.0 * c * d) / disc;
    const double v0 = (b * d - 2.0 * a * e) / disc;

    // Constant term after translating conic center to origin:
    // a*(u-u0)^2 + b*(u-u0)*(v-v0) + c*(v-v0)^2 = K
    const double fc = a * u0 * u0 + b * u0 * v0 + c * v0 * v0 + d * u0 + e * v0 + f;
    const double K = -fc;
    if (!Geometry::isFinite(K) || K <= 1e-12) {
        result.status = EllipseFitStatus::NoRealEllipse;
        result.message = "Fitted conic has non-positive scale constant (imaginary or point ellipse).";
        return result;
    }

    // Eigenvalues of the 2x2 symmetric matrix Q = [[a, b/2], [b/2, c]]
    const double diffAC = a - c;
    const double eigSpread = std::sqrt(diffAC * diffAC + b * b);
    const double muMinor = 0.5 * ((a + c) - eigSpread); // Smaller eigenvalue -> semi-major axis
    const double muMajor = 0.5 * ((a + c) + eigSpread); // Larger eigenvalue  -> semi-minor axis

    if (!Geometry::isFinite(muMinor) || !Geometry::isFinite(muMajor) || muMinor <= 1e-12 || muMajor <= 1e-12) {
        result.status = EllipseFitStatus::NumericalInstability;
        result.message = "Quadratic form eigenvalues are degenerate.";
        return result;
    }

    const double semiMajorNorm = std::sqrt(K / muMinor);
    const double semiMinorNorm = std::sqrt(K / muMajor);

    if (!Geometry::isFinite(semiMajorNorm) || !Geometry::isFinite(semiMinorNorm) ||
        semiMajorNorm > MAX_AXIS_TO_SCALE_RATIO ||
        (semiMajorNorm / semiMinorNorm) > MAX_ASPECT_RATIO) {
        result.status = EllipseFitStatus::CollinearOrDegenerate;
        result.message = "Fitted ellipse is excessively elongated or unbounded for these points.";
        return result;
    }

    // Angle of the semi-major axis (eigenvector corresponding to muMinor)
    double angleRadians = 0.0;
    if (eigSpread > 1e-12 * (a + c)) {
        if (c >= a) {
            angleRadians = std::atan2(-0.5 * b, c - muMinor);
        } else {
            angleRadians = std::atan2(a - muMinor, -0.5 * b);
        }
    }

    // Un-normalize back to logical grid coordinates
    const double cx = meanX + scale * u0;
    const double cy = meanY + scale * v0;
    const double semiMajor = scale * semiMajorNorm;
    const double semiMinor = scale * semiMinorNorm;

    if (!Geometry::isFinite(cx) || !Geometry::isFinite(cy) ||
        !Geometry::isFinite(semiMajor) || !Geometry::isFinite(semiMinor) ||
        !Geometry::isFinite(angleRadians)) {
        result.status = EllipseFitStatus::NumericalInstability;
        result.message = "Un-normalized ellipse parameters are non-finite.";
        return result;
    }

    result.ellipse = Geometry::Ellipse2D(Geometry::Point2D(cx, cy), semiMajor, semiMinor, angleRadians, true);
    result.status = EllipseFitStatus::Success;
    result.message = "Best-fit ellipse computed successfully.";
    result.rmsSampsonError = computeRmsSampsonError(normPts, a, b, c, d, e, f, scale);
    return result;
}
