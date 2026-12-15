#ifndef CircleFitter_h
#define CircleFitter_h

#include "GeometryUtils.h"
#include <string>
#include <vector>

//! Status codes returned by CircleFitter::fit.
enum class CircleFitStatus
{
    Success,
    InsufficientPoints,
    CollinearOrDegenerate,
    NumericalInstability
};

//! Result of fitting a best-fit circle to a set of 2D points.
struct CircleFitResult
{
    Geometry::Circle2D circle;
    CircleFitStatus status;
    std::string message;
    double rmsError;
    int lmIterations;

    CircleFitResult()
        : status(CircleFitStatus::InsufficientPoints)
        , rmsError(0.0)
        , lmIterations(0)
    {
    }

    bool succeeded() const
    {
        return status == CircleFitStatus::Success && circle.valid;
    }
};

//! CircleFitter computes the geometric least-squares best-fit circle for a set of 2D points
//! without any third-party libraries.
//!
//! Two-stage algorithm:
//!   Stage 1 (Algebraic initialization): Centroid-centered Kasa least-squares fit, which decouples
//!           the 3x3 normal equations into a well-conditioned 2x2 symmetric system and provides a
//!           scale-invariant collinearity test.
//!   Stage 2 (Geometric refinement): Levenberg-Marquardt damped Gauss-Newton minimization of the
//!           true orthogonal Euclidean distance objective sum_i (||p_i - c|| - R)^2, eliminating
//!           the small-radius bias of purely algebraic fits on short noisy arcs.
class CircleFitter
{
public:
    //! Fit the best-fit circle to the supplied points (in logical grid coordinates).
    static CircleFitResult fit(const std::vector<Geometry::Point2D>& points);
};

#endif // CircleFitter_h
