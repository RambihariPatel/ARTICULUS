#ifndef EllipseFitter_h
#define EllipseFitter_h

#include "GeometryUtils.h"
#include <string>
#include <vector>

//! Status codes returned by EllipseFitter::fit.
enum class EllipseFitStatus
{
    Success,
    InsufficientPoints,
    CollinearOrDegenerate,
    NoRealEllipse,
    NumericalInstability
};

//! Result of fitting a best-fit rotated ellipse to a set of 2D points.
struct EllipseFitResult
{
    Geometry::Ellipse2D ellipse;
    EllipseFitStatus status;
    std::string message;
    double rmsSampsonError;

    EllipseFitResult()
        : status(EllipseFitStatus::InsufficientPoints)
        , rmsSampsonError(0.0)
    {
    }

    bool succeeded() const
    {
        return status == EllipseFitStatus::Success && ellipse.valid;
    }
};

//! EllipseFitter implements the numerically stable Halir-Flusser (1998) formulation
//! of Fitzgibbon-Pilu-Fisher Direct Least-Squares Fitting of Ellipses with zero
//! third-party dependencies.
//!
//! Key properties:
//!   - Guaranteed to produce an ellipse (enforces 4*a*c - b^2 > 0 directly in the
//!     reduced 3x3 eigensystem).
//!   - Isotropic centroid-and-RMS normalization before forming scatter matrices ensures
//!     excellent numerical conditioning on arbitrary grid subsets.
//!   - Handles horizontal, vertical, arbitrarily rotated, and circular point distributions.
class EllipseFitter
{
public:
    //! Fit the best-fit ellipse to the supplied points (in logical grid coordinates).
    static EllipseFitResult fit(const std::vector<Geometry::Point2D>& points);
};

#endif // EllipseFitter_h
