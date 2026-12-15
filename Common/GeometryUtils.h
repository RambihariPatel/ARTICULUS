#ifndef GeometryUtils_h
#define GeometryUtils_h

#include <cmath>
#include <cstddef>

namespace Geometry
{
    static const double PI = 3.14159265358979323846;
    static const double EPSILON = 1e-12;

    //! 2D point or vector in double precision.
    struct Point2D
    {
        double x;
        double y;

        Point2D()
            : x(0.0)
            , y(0.0)
        {
        }

        Point2D(double px, double py)
            : x(px)
            , y(py)
        {
        }
    };

    //! Integer grid coordinates (column, row).
    struct GridCoord
    {
        int col;
        int row;

        GridCoord()
            : col(0)
            , row(0)
        {
        }

        GridCoord(int c, int r)
            : col(c)
            , row(r)
        {
        }

        bool operator==(const GridCoord& other) const
        {
            return col == other.col && row == other.row;
        }
    };

    //! RGB color triplet (0-255 per channel).
    struct ColorRGB
    {
        unsigned char r;
        unsigned char g;
        unsigned char b;

        ColorRGB(unsigned char red, unsigned char green, unsigned char blue)
            : r(red)
            , g(green)
            , b(blue)
        {
        }
    };

    //! Shared visual palette constants to eliminate hard-coded RGB literals across modules.
    namespace Palette
    {
        static const ColorRGB GridGray(180, 180, 180);
        static const ColorRGB SelectedBlue(0, 0, 255);
        static const ColorRGB OriginalCircleBlue(0, 0, 180);
        static const ColorRGB PreviewCircleBlue(70, 130, 220);
        static const ColorRGB BoundingCircleRed(240, 0, 0);
        static const ColorRGB FittedCurveRed(220, 20, 20);
    }

    //! Representation of a 2D circle.
    struct Circle2D
    {
        Point2D center;
        double radius;
        bool valid;

        Circle2D()
            : center(0.0, 0.0)
            , radius(0.0)
            , valid(false)
        {
        }

        Circle2D(const Point2D& c, double r, bool isValid = true)
            : center(c)
            , radius(r)
            , valid(isValid)
        {
        }
    };

    //! Representation of a general rotated 2D ellipse.
    struct Ellipse2D
    {
        Point2D center;
        double semiMajor;
        double semiMinor;
        double angleRadians;
        bool valid;

        Ellipse2D()
            : center(0.0, 0.0)
            , semiMajor(0.0)
            , semiMinor(0.0)
            , angleRadians(0.0)
            , valid(false)
        {
        }

        Ellipse2D(const Point2D& c, double a, double b, double angle, bool isValid = true)
            : center(c)
            , semiMajor(a)
            , semiMinor(b)
            , angleRadians(angle)
            , valid(isValid)
        {
        }
    };

    //! Compute squared Euclidean distance between two 2D points.
    double distanceSquared(const Point2D& a, const Point2D& b);

    //! Compute Euclidean distance between two 2D points.
    double distance(const Point2D& a, const Point2D& b);

    //! Clamp a value to the closed interval [low, high].
    double clamp(double value, double low, double high);

    //! Check whether a floating-point value is finite (neither NaN nor +/-Inf).
    bool isFinite(double value);

    //! Solve a 2x2 linear system A * x = b with scale-aware singularity detection.
    //! \return true if the system is well-conditioned and solved; false otherwise.
    bool solveLinearSystem2x2(const double A[2][2], const double b[2], double x[2],
                              double relativeTolerance = 1e-12);

    //! Solve a 3x3 linear system A * x = b using Gaussian elimination with partial pivoting.
    //! \return true if the system is non-singular and solved; false otherwise.
    bool solveLinearSystem3x3(const double A[3][3], const double b[3], double x[3],
                              double pivotTolerance = 1e-12);

    //! Invert a 3x3 matrix using Gaussian elimination with partial pivoting.
    //! \return true if A is invertible; false if singular or ill-conditioned.
    bool invertMatrix3x3(const double A[3][3], double invA[3][3],
                         double pivotTolerance = 1e-12);

    //! Find all real roots of the monic cubic polynomial: x^3 + a2*x^2 + a1*x + a0 = 0.
    //! Uses Vieta's trigonometric / Cardano closed-form formulas followed by Newton-Raphson polishing.
    //! \param roots  Output array receiving the real roots in ascending order.
    //! \return Number of real roots found (1, 2, or 3).
    int solveMonicCubicRealRoots(double a2, double a1, double a0, double roots[3]);

    //! Compute a unit-length nullspace vector v such that M * v ~= 0 for a singular 3x3 matrix M.
    //! Uses the best-conditioned pair of row cross products (with rank-1 fallback).
    //! \return true if a valid unit vector was found.
    bool computeNullspaceVector3x3(const double M[3][3], double v[3]);

} // namespace Geometry

#endif // GeometryUtils_h
