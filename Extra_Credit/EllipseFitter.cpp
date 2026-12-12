#include "EllipseFitter.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace Articulus {

namespace {

using Mat3 = std::array<std::array<double, 3>, 3>;
using Vec3 = std::array<double, 3>;

Mat3 matMul3(const Mat3& A, const Mat3& B) {
    Mat3 C{};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            double s = 0.0;
            for (int k = 0; k < 3; ++k) {
                s += A[i][k] * B[k][j];
            }
            C[i][j] = s;
        }
    }
    return C;
}

Vec3 matVec3(const Mat3& A, const Vec3& v) {
    Vec3 out{};
    for (int i = 0; i < 3; ++i) {
        out[i] = A[i][0] * v[0] + A[i][1] * v[1] + A[i][2] * v[2];
    }
    return out;
}

bool invert3x3(const Mat3& M, Mat3& invOut) {
    for (int col = 0; col < 3; ++col) {
        std::vector<std::vector<double>> A(3, std::vector<double>(3, 0.0));
        std::vector<double> rhs(3, 0.0);
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                A[r][c] = M[r][c];
            }
        }
        rhs[static_cast<size_t>(col)] = 1.0;

        std::vector<double> sol;
        if (!solveLinearSystem(A, rhs, sol, 1e-12)) {
            return false;
        }
        for (int r = 0; r < 3; ++r) {
            invOut[r][col] = sol[static_cast<size_t>(r)];
        }
    }
    return true;
}

// Finds all real roots of the monic cubic: t^3 + c2*t^2 + c1*t + c0 = 0.
std::vector<double> solveCubicRealRoots(double c2, double c1, double c0) {
    std::vector<double> roots;
    const double p = c1 - (c2 * c2) / 3.0;
    const double q = (2.0 * c2 * c2 * c2) / 27.0 - (c2 * c1) / 3.0 + c0;
    const double disc = 0.25 * q * q + (p * p * p) / 27.0;
    const double shift = -c2 / 3.0;

    if (disc > 1e-14) {
        const double sqrtDisc = std::sqrt(disc);
        const double u = std::cbrt(-0.5 * q + sqrtDisc);
        const double v = std::cbrt(-0.5 * q - sqrtDisc);
        roots.push_back(u + v + shift);
    } else if (std::fabs(disc) <= 1e-14) {
        const double u = std::cbrt(-0.5 * q);
        roots.push_back(2.0 * u + shift);
        roots.push_back(-u + shift);
    } else {
        const double r = std::sqrt(-p / 3.0);
        double arg = (-0.5 * q) / (r * r * r);
        arg = std::max(-1.0, std::min(1.0, arg));
        const double phi = std::acos(arg);
        for (int k = 0; k < 3; ++k) {
            roots.push_back(2.0 * r * std::cos((phi + 2.0 * kPi * k) / 3.0) + shift);
        }
    }
    return roots;
}

// Computes a unit nullspace vector of a singular 3x3 matrix (M - lambda*I)
// using cross products of its rows.
bool nullVector3x3(const Mat3& A, Vec3& outVec) {
    auto cross = [](const Vec3& a, const Vec3& b) -> Vec3 {
        return {
            a[1] * b[2] - a[2] * b[1],
            a[2] * b[0] - a[0] * b[2],
            a[0] * b[1] - a[1] * b[0]
        };
    };

    const Vec3 r0 = A[0];
    const Vec3 r1 = A[1];
    const Vec3 r2 = A[2];

    const std::array<Vec3, 3> candidates = {
        cross(r0, r1),
        cross(r0, r2),
        cross(r1, r2)
    };

    double bestNormSq = -1.0;
    Vec3 best{};
    for (const auto& c : candidates) {
        const double nSq = c[0] * c[0] + c[1] * c[1] + c[2] * c[2];
        if (nSq > bestNormSq) {
            bestNormSq = nSq;
            best = c;
        }
    }

    if (bestNormSq <= 1e-24) {
        return false;
    }

    const double invNorm = 1.0 / std::sqrt(bestNormSq);
    outVec = {best[0] * invNorm, best[1] * invNorm, best[2] * invNorm};
    return true;
}

} // namespace

EllipseFitResult EllipseFitter::fit(const std::vector<Point2D>& points) {
    EllipseFitResult result;

    const std::vector<Point2D> uniquePts = deduplicatePoints(points);
    if (uniquePts.size() < 5) {
        result.errorMessage = "At least 5 distinct non-collinear points are required to fit an ellipse.";
        return result;
    }
    if (areCollinear(uniquePts)) {
        result.errorMessage = "Selected points are collinear; cannot fit an ellipse.";
        return result;
    }

    // 1. Normalize coordinates for numerical stability: u = (x - mx)/s, v = (y - my)/s.
    const size_t n = uniquePts.size();
    double mx = 0.0, my = 0.0;
    for (const auto& p : uniquePts) {
        mx += p.x;
        my += p.y;
    }
    mx /= static_cast<double>(n);
    my /= static_cast<double>(n);

    double scale = 0.0;
    for (const auto& p : uniquePts) {
        scale = std::max(scale, std::fabs(p.x - mx));
        scale = std::max(scale, std::fabs(p.y - my));
    }
    if (scale <= kEpsilon) {
        result.errorMessage = "Degenerate point distribution.";
        return result;
    }

    // 2. Build scatter matrices S1 = D1^T D1, S2 = D1^T D2, S3 = D2^T D2
    //    where D1 = [u^2, u*v, v^2] and D2 = [u, v, 1].
    Mat3 S1{}, S2{}, S3{};
    for (const auto& p : uniquePts) {
        const double u = (p.x - mx) / scale;
        const double v = (p.y - my) / scale;
        const Vec3 d1 = {u * u, u * v, v * v};
        const Vec3 d2 = {u, v, 1.0};

        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                S1[i][j] += d1[i] * d1[j];
                S2[i][j] += d1[i] * d2[j];
                S3[i][j] += d2[i] * d2[j];
            }
        }
    }

    Mat3 S3Inv{};
    if (!invert3x3(S3, S3Inv)) {
        result.errorMessage = "Points are poorly distributed; cannot invert scatter matrix.";
        return result;
    }

    // T = -S3^{-1} * S2^T
    Mat3 S2T{};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            S2T[i][j] = S2[j][i];
        }
    }
    Mat3 T = matMul3(S3Inv, S2T);
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            T[i][j] = -T[i][j];
        }
    }

    // Reduced scatter matrix: Q = S1 + S2 * T
    Mat3 S2xT = matMul3(S2, T);
    Mat3 Q{};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            Q[i][j] = S1[i][j] + S2xT[i][j];
        }
    }

    // Constraint matrix C1 = [[0,0,2],[0,-1,0],[2,0,0]],
    // so C1^{-1} = [[0,0,0.5],[0,-1,0],[0.5,0,0]].
    const Mat3 C1Inv = {{
        {0.0,  0.0, 0.5},
        {0.0, -1.0, 0.0},
        {0.5,  0.0, 0.0}
    }};

    const Mat3 M = matMul3(C1Inv, Q);

    // 3. Characteristic polynomial of 3x3 matrix M:
    //    det(M - lambda*I) = -lambda^3 + tr(M)*lambda^2 - s2*lambda + det(M) = 0
    //    => lambda^3 - tr(M)*lambda^2 + s2*lambda - det(M) = 0.
    const double tr = M[0][0] + M[1][1] + M[2][2];
    const double s2 =
        (M[0][0] * M[1][1] - M[0][1] * M[1][0]) +
        (M[0][0] * M[2][2] - M[0][2] * M[2][0]) +
        (M[1][1] * M[2][2] - M[1][2] * M[2][1]);
    const double detM =
        M[0][0] * (M[1][1] * M[2][2] - M[1][2] * M[2][1]) -
        M[0][1] * (M[1][0] * M[2][2] - M[1][2] * M[2][0]) +
        M[0][2] * (M[1][0] * M[2][1] - M[1][1] * M[2][0]);

    const std::vector<double> eigenvalues = solveCubicRealRoots(-tr, s2, -detM);

    // 4. Pick the eigenvector a1 = [A, B, C]^T satisfying 4*A*C - B^2 > 0
    //    with the smallest non-negative residual (eigenvalue).
    bool found = false;
    Vec3 bestA1{};
    double bestEval = 1e300;

    for (double lambda : eigenvalues) {
        Mat3 shifted = M;
        shifted[0][0] -= lambda;
        shifted[1][1] -= lambda;
        shifted[2][2] -= lambda;

        Vec3 v{};
        if (!nullVector3x3(shifted, v)) {
            continue;
        }

        const double cond = 4.0 * v[0] * v[2] - v[1] * v[1];
        if (cond > 1e-10) {
            if (!found || lambda < bestEval) {
                found = true;
                bestEval = lambda;
                bestA1 = v;
            }
        }
    }

    if (!found) {
        result.errorMessage = "Could not find a valid ellipse for the selected points.";
        return result;
    }

    const Vec3 a2 = matVec3(T, bestA1);

    // Normalized conic: A*u^2 + B*u*v + C*v^2 + D*u + E*v + F = 0
    double A = bestA1[0];
    double B = bestA1[1];
    double C = bestA1[2];
    double D = a2[0];
    double E = a2[1];
    double F = a2[2];

    const double disc = B * B - 4.0 * A * C;
    if (disc >= -1e-12) {
        result.errorMessage = "Fitted conic is not a valid ellipse.";
        return result;
    }

    // 5. Extract geometric parameters in normalized coordinates.
    const double u0 = (2.0 * C * D - B * E) / disc;
    const double v0 = (2.0 * A * E - B * D) / disc;

    // Evaluate constant term at the center: F' = A*u0^2 + B*u0*v0 + C*v0^2 + D*u0 + E*v0 + F.
    const double Fcenter = A * u0 * u0 + B * u0 * v0 + C * v0 * v0 + D * u0 + E * v0 + F;
    const double theta = 0.5 * std::atan2(B, A - C);
    const double cosT = std::cos(theta);
    const double sinT = std::sin(theta);

    const double Arot = A * cosT * cosT + B * cosT * sinT + C * sinT * sinT;
    const double Crot = A * sinT * sinT - B * cosT * sinT + C * cosT * cosT;

    if (std::fabs(Arot) <= kEpsilon || std::fabs(Crot) <= kEpsilon) {
        result.errorMessage = "Degenerate ellipse axes.";
        return result;
    }

    const double rxSq = -Fcenter / Arot;
    const double rySq = -Fcenter / Crot;

    if (!std::isfinite(rxSq) || !std::isfinite(rySq) || rxSq <= kEpsilon || rySq <= kEpsilon) {
        result.errorMessage = "Fitted ellipse has non-positive axis length.";
        return result;
    }

    double semiMajor = std::sqrt(rxSq) * scale;
    double semiMinor = std::sqrt(rySq) * scale;
    double angle = theta;

    // Ensure semiMajor >= semiMinor and adjust orientation angle accordingly.
    if (semiMinor > semiMajor) {
        std::swap(semiMajor, semiMinor);
        angle += 0.5 * kPi;
    }

    // Normalize angle into [-pi/2, pi/2).
    while (angle >= 0.5 * kPi) angle -= kPi;
    while (angle < -0.5 * kPi) angle += kPi;

    if (!std::isfinite(semiMajor) || !std::isfinite(semiMinor) || semiMajor > 1e6) {
        result.errorMessage = "Unstable ellipse fit (axes too large).";
        return result;
    }

    result.ellipse.center = Point2D(u0 * scale + mx, v0 * scale + my);
    result.ellipse.semiMajor = semiMajor;
    result.ellipse.semiMinor = semiMinor;
    result.ellipse.angleRad = angle;
    result.ellipse.valid = true;
    result.success = true;
    return result;
}

} // namespace Articulus
