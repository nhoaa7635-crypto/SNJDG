#pragma once
#include <glm/glm.hpp>
#include <cmath>

struct OrbitalParameters {
    double a; // 半长轴
    double e; // 偏心率
    double i; // 倾角 (rad)
    double Omega; // 升交点经度
    double omega; // 近拱点幅角
    double M0; // 平近点角 at epoch
    double epoch; // epoch time
    double mu; // 引力参数
};

class OrbitalSimulator {
public:
    static glm::dvec3 calculatePosition(const OrbitalParameters& p, double t) {
        if (p.a < 1e-9) return glm::dvec3(0.0); // Avoid division by zero for the Sun
        double n = std::sqrt(p.mu / (p.a * p.a * p.a));
        double M = p.M0 + n * (t - p.epoch);
        double E = solveKepler(M, p.e);
        double cosE = cos(E), sinE = sin(E);
        double x = p.a * (cosE - p.e);
        double y = p.a * std::sqrt(1 - p.e * p.e) * sinE;
        double cosw = cos(p.omega), sinw = sin(p.omega);
        double cosO = cos(p.Omega), sinO = sin(p.Omega);
        double cosi = cos(p.i), sini = sin(p.i);

        double X = (cosO * cosw - sinO * sinw * cosi) * x + (-cosO * sinw - sinO * cosw * cosi) * y;
        double Y = (sinO * cosw + cosO * sinw * cosi) * x + (-sinO * sinw + cosO * cosw * cosi) * y;
        double Z = (sinw * sini) * x + (cosw * sini) * y;
        return glm::dvec3(X, Y, Z);
    }

private:
    static double solveKepler(double M, double e) {
        double E = M;
        // For low eccentricity, E is close to M. For high eccentricity, more iterations are needed.
        // A better initial guess for high e is E = M + e * sin(M).
        if (e > 0.8) {
            E = M + e * sin(M);
        }
        for (int iter = 0; iter < 100; ++iter) {
            double f = E - e * sin(E) - M;
            double fp = 1 - e * cos(E);
            double d = f / fp;
            E -= d;
            if (fabs(d) < 1e-12) break;
        }
        return E;
    }
};
