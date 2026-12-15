#include "GeometryUtils.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace Geometry
{
    double distanceSquared(const Point2D& a, const Point2D& b)
    {
        const double dx = a.x - b.x;
        const double dy = a.y - b.y;
        return dx * dx + dy * dy;
    }

    double distance(const Point2D& a, const Point2D& b)
    {
        return std::sqrt(distanceSquared(a, b));
    }

    double clamp(double value, double low, double high)
    {
        if (value < low) {
            return low;
        }
        if (value > high) {
            return high;
        }
        return value;
    }

    bool isFinite(double value)
    {
        return std::isfinite(value);
    }

    bool solveLinearSystem2x2(const double A[2][2], const double b[2], double x[2],
                              double relativeTolerance)
    {
        const double det = A[0][0] * A[1][1] - A[0][1] * A[1][0];
        const double scale = (std::fabs(A[0][0]) + std::fabs(A[0][1])) *
                             (std::fabs(A[1][0]) + std::fabs(A[1][1]));

        if (scale <= EPSILON || std::fabs(det) <= relativeTolerance * scale) {
            return false;
        }

        x[0] = (b[0] * A[1][1] - A[0][1] * b[1]) / det;
        x[1] = (A[0][0] * b[1] - b[0] * A[1][0]) / det;
        return isFinite(x[0]) && isFinite(x[1]);
    }

    bool solveLinearSystem3x3(const double A[3][3], const double b[3], double x[3],
                              double pivotTolerance)
    {
        double aug[3][4];
        double maxAbsEntry = 0.0;
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                aug[r][c] = A[r][c];
                const double absVal = std::fabs(A[r][c]);
                if (absVal > maxAbsEntry) {
                    maxAbsEntry = absVal;
                }
            }
            aug[r][3] = b[r];
        }

        if (maxAbsEntry <= EPSILON) {
            return false;
        }

        const double scaledTol = pivotTolerance * maxAbsEntry;

        // Forward elimination with partial pivoting
        for (int col = 0; col < 3; ++col) {
            int pivotRow = col;
            double maxPivot = std::fabs(aug[col][col]);
            for (int row = col + 1; row < 3; ++row) {
                const double candidate = std::fabs(aug[row][col]);
                if (candidate > maxPivot) {
                    maxPivot = candidate;
                    pivotRow = row;
                }
            }

            if (maxPivot <= scaledTol) {
                return false;
            }

            if (pivotRow != col) {
                for (int k = col; k < 4; ++k) {
                    std::swap(aug[col][k], aug[pivotRow][k]);
                }
            }

            const double pivotVal = aug[col][col];
            for (int row = col + 1; row < 3; ++row) {
                const double factor = aug[row][col] / pivotVal;
                aug[row][col] = 0.0;
                for (int k = col + 1; k < 4; ++k) {
                    aug[row][k] -= factor * aug[col][k];
                }
            }
        }

        // Back substitution
        for (int row = 2; row >= 0; --row) {
            double rhs = aug[row][3];
            for (int col = row + 1; col < 3; ++col) {
                rhs -= aug[row][col] * x[col];
            }
            x[row] = rhs / aug[row][row];
            if (!isFinite(x[row])) {
                return false;
            }
        }

        return true;
    }

    bool invertMatrix3x3(const double A[3][3], double invA[3][3], double pivotTolerance)
    {
        double aug[3][6];
        double maxAbsEntry = 0.0;
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                aug[r][c] = A[r][c];
                aug[r][c + 3] = (r == c) ? 1.0 : 0.0;
                const double absVal = std::fabs(A[r][c]);
                if (absVal > maxAbsEntry) {
                    maxAbsEntry = absVal;
                }
            }
        }

        if (maxAbsEntry <= EPSILON) {
            return false;
        }

        const double scaledTol = pivotTolerance * maxAbsEntry;

        // Gauss-Jordan elimination with partial pivoting
        for (int col = 0; col < 3; ++col) {
            int pivotRow = col;
            double maxPivot = std::fabs(aug[col][col]);
            for (int row = col + 1; row < 3; ++row) {
                const double candidate = std::fabs(aug[row][col]);
                if (candidate > maxPivot) {
                    maxPivot = candidate;
                    pivotRow = row;
                }
            }

            if (maxPivot <= scaledTol) {
                return false;
            }

            if (pivotRow != col) {
                for (int k = 0; k < 6; ++k) {
                    std::swap(aug[col][k], aug[pivotRow][k]);
                }
            }

            const double invPivot = 1.0 / aug[col][col];
            for (int k = 0; k < 6; ++k) {
                aug[col][k] *= invPivot;
            }

            for (int row = 0; row < 3; ++row) {
                if (row == col) {
                    continue;
                }
                const double factor = aug[row][col];
                for (int k = 0; k < 6; ++k) {
                    aug[row][k] -= factor * aug[col][k];
                }
            }
        }

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                invA[r][c] = aug[r][c + 3];
                if (!isFinite(invA[r][c])) {
                    return false;
                }
            }
        }

        return true;
    }

    namespace
    {
        double cbrtSigned(double v)
        {
            if (v < 0.0) {
                return -std::pow(-v, 1.0 / 3.0);
            }
            return std::pow(v, 1.0 / 3.0);
        }

        double polishCubicRoot(double a2, double a1, double a0, double x)
        {
            for (int iter = 0; iter < 6; ++iter) {
                const double fx = ((x + a2) * x + a1) * x + a0;
                const double dfx = (3.0 * x + 2.0 * a2) * x + a1;
                if (std::fabs(dfx) <= 1e-15) {
                    break;
                }
                const double step = fx / dfx;
                x -= step;
                if (std::fabs(step) <= 1e-14 * (1.0 + std::fabs(x))) {
                    break;
                }
            }
            return x;
        }
    }

    int solveMonicCubicRealRoots(double a2, double a1, double a0, double roots[3])
    {
        // Depress cubic via x = t - a2/3 -> t^3 + p*t + q = 0
        const double a2Over3 = a2 / 3.0;
        const double p = a1 - a2 * a2 / 3.0;
        const double q = (2.0 * a2 * a2 * a2) / 27.0 - (a2 * a1) / 3.0 + a0;
        const double halfQ = 0.5 * q;
        const double thirdP = p / 3.0;
        const double discriminant = halfQ * halfQ + thirdP * thirdP * thirdP;

        int count = 0;
        if (discriminant <= 1e-14 * (1.0 + std::fabs(p * p * p) + q * q)) {
            // Three real roots (or repeated real roots)
            if (p >= -1e-15) {
                // Triple root at t = 0
                roots[0] = -a2Over3;
                roots[1] = -a2Over3;
                roots[2] = -a2Over3;
                count = 3;
            } else {
                const double rho = std::sqrt(-thirdP);
                const double rhoCubed = rho * rho * rho;
                const double cosArg = clamp(-halfQ / rhoCubed, -1.0, 1.0);
                const double phi = std::acos(cosArg) / 3.0;
                const double twoRho = 2.0 * rho;
                const double twoPiOver3 = (2.0 * PI) / 3.0;

                roots[0] = polishCubicRoot(a2, a1, a0, twoRho * std::cos(phi) - a2Over3);
                roots[1] = polishCubicRoot(a2, a1, a0, twoRho * std::cos(phi + twoPiOver3) - a2Over3);
                roots[2] = polishCubicRoot(a2, a1, a0, twoRho * std::cos(phi - twoPiOver3) - a2Over3);
                count = 3;
            }
        } else {
            // One real root
            const double sqrtD = std::sqrt(discriminant);
            const double u = cbrtSigned(-halfQ + sqrtD);
            const double v = cbrtSigned(-halfQ - sqrtD);
            roots[0] = polishCubicRoot(a2, a1, a0, (u + v) - a2Over3);
            count = 1;
        }

        std::sort(roots, roots + count);
        return count;
    }

    bool computeNullspaceVector3x3(const double M[3][3], double v[3])
    {
        // For a rank-2 3x3 matrix, the cross product of any two linearly independent rows
        // is orthogonal to all three rows (hence in the nullspace). Pick the pair with
        // the largest cross-product norm for optimal numerical stability.
        static const int rowPairs[3][2] = { { 0, 1 }, { 0, 2 }, { 1, 2 } };

        double bestNormSq = -1.0;
        double bestVec[3] = { 0.0, 0.0, 0.0 };

        for (int p = 0; p < 3; ++p) {
            const int r1 = rowPairs[p][0];
            const int r2 = rowPairs[p][1];

            const double cx = M[r1][1] * M[r2][2] - M[r1][2] * M[r2][1];
            const double cy = M[r1][2] * M[r2][0] - M[r1][0] * M[r2][2];
            const double cz = M[r1][0] * M[r2][1] - M[r1][1] * M[r2][0];
            const double normSq = cx * cx + cy * cy + cz * cz;

            if (normSq > bestNormSq) {
                bestNormSq = normSq;
                bestVec[0] = cx;
                bestVec[1] = cy;
                bestVec[2] = cz;
            }
        }

        if (bestNormSq > 1e-28) {
            const double invNorm = 1.0 / std::sqrt(bestNormSq);
            v[0] = bestVec[0] * invNorm;
            v[1] = bestVec[1] * invNorm;
            v[2] = bestVec[2] * invNorm;
            return true;
        }

        // Rank-1 fallback: find the row with the largest norm and take a vector orthogonal to it.
        int bestRow = -1;
        double maxRowNormSq = 0.0;
        for (int r = 0; r < 3; ++r) {
            const double nSq = M[r][0] * M[r][0] + M[r][1] * M[r][1] + M[r][2] * M[r][2];
            if (nSq > maxRowNormSq) {
                maxRowNormSq = nSq;
                bestRow = r;
            }
        }

        if (bestRow < 0 || maxRowNormSq <= 1e-28) {
            v[0] = 1.0;
            v[1] = 0.0;
            v[2] = 0.0;
            return true;
        }

        const double rx = M[bestRow][0];
        const double ry = M[bestRow][1];
        const double rz = M[bestRow][2];
        double ortho[3];
        if (std::fabs(rx) >= std::fabs(ry)) {
            ortho[0] = -rz;
            ortho[1] = 0.0;
            ortho[2] = rx;
        } else {
            ortho[0] = 0.0;
            ortho[1] = -rz;
            ortho[2] = ry;
        }

        const double nSq = ortho[0] * ortho[0] + ortho[1] * ortho[1] + ortho[2] * ortho[2];
        if (nSq <= 1e-28) {
            return false;
        }

        const double invNorm = 1.0 / std::sqrt(nSq);
        v[0] = ortho[0] * invNorm;
        v[1] = ortho[1] * invNorm;
        v[2] = ortho[2] * invNorm;
        return true;
    }

} // namespace Geometry
