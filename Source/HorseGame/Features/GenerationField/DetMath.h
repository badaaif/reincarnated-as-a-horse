#pragma once
// DetMath: transcendental functions that return the same bits on every platform.
//
// Peers rebuild the world from a replicated seed, so a Linux dedicated server and Windows or Mac
// clients must agree on every threshold that places a tree, a rock or a collision shape. The C
// library's sin, cos, pow and hypot may differ in the last bit between platforms, and clang may
// fuse a multiply and an add into one FMA instruction (arm64 always can). Either can move a
// placement across a threshold.
//
// These functions use only IEEE basic operations (+ - * /), sqrt, floor, fabs, ldexp and frexp,
// which are exact on every conforming platform, with fixed polynomials (from fdlibm). They are
// within a few ulps of the C library. Pair them with GENFIELD_EXACT_BEGIN/END around any header
// whose arithmetic decides placement, so the compiler never contracts a*b+c into an FMA there.
//
// goldenHash() digests the outputs over a fixed input set. The offline tests and the engine test
// HorseGame.GenerationField.DetMathGolden both compare it with kGoldenHash, so any platform or
// compiler that rounds differently fails instead of silently desynchronising.
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>

// No FMA contraction between BEGIN and END. Clang (UE on Linux and Mac, and clang-cl) saves and
// restores the state; GCC (the offline tools) does the same with push_options; MSVC's default
// /fp:precise does not contract, and fp_contract(off) makes sure.
#if defined(__clang__)
#define GENFIELD_EXACT_BEGIN _Pragma("float_control(push)") _Pragma("clang fp contract(off)")
#define GENFIELD_EXACT_END _Pragma("float_control(pop)")
#elif defined(_MSC_VER)
#define GENFIELD_EXACT_BEGIN __pragma(fp_contract(off))
#define GENFIELD_EXACT_END
#elif defined(__GNUC__)
#define GENFIELD_EXACT_BEGIN _Pragma("GCC push_options") _Pragma("GCC optimize(\"fp-contract=off\")")
#define GENFIELD_EXACT_END _Pragma("GCC pop_options")
#else
#define GENFIELD_EXACT_BEGIN
#define GENFIELD_EXACT_END
#endif

GENFIELD_EXACT_BEGIN

namespace genfield::dm
{

inline constexpr double kPi = 3.14159265358979311600e+00;

namespace detail
{
// sin and cos on [-pi/4, pi/4] (fdlibm __kernel_sin / __kernel_cos).
inline double kernelSin(double x)
{
    const double z = x * x;
    const double r = 8.33333333332248946124e-03 +
                     z * (-1.98412698298579493134e-04 +
                          z * (2.75573137070700676789e-06 + z * (-2.50507602534068634195e-08 + z * 1.58969099521155010221e-10)));
    return x + x * z * (-1.66666666666666324348e-01 + z * r);
}

inline double kernelCos(double x)
{
    const double z = x * x;
    const double r = z * (4.16666666666666019037e-02 +
                          z * (-1.38888888888741095749e-03 +
                               z * (2.48015872894767294178e-05 +
                                    z * (-2.75573143513906633035e-07 + z * (2.08757232129817482790e-09 + z * -1.13596475577881948265e-11)))));
    const double hz = 0.5 * z;
    const double w = 1.0 - hz;
    return w + (((1.0 - w) - hz) + z * r);
}

// x = k*pi/2 + r with |r| <= pi/4 (Cody-Waite, three parts). pio2_1 and pio2_2 carry 33 bits, so
// k*pio2_1 and k*pio2_2 are exact for |k| < 2^20, about |x| < 1.6e6 radians. Beyond that the
// result loses accuracy but stays the same on every platform.
inline double reduce(double x, int& quadrant)
{
    const double k = std::floor(x * 6.36619772367581382433e-01 + 0.5);
    double r = x - k * 1.57079632673412561417e+00;
    r -= k * 6.07710050630396597660e-11;
    r -= k * 2.02226624871116645580e-21;
    const double q = k - 4.0 * std::floor(k / 4.0);
    quadrant = int(q);
    return r;
}

// atan on [0, inf) (fdlibm s_atan.c).
inline double atanPositive(double x)
{
    static constexpr double hi[] = {4.63647609000806093515e-01, 7.85398163397448278999e-01, 9.82793723247329054082e-01,
                                    1.57079632679489655800e+00};
    static constexpr double lo[] = {2.26987774529616870924e-17, 3.06161699786838301793e-17, 1.39033110312309984516e-17,
                                    6.12323399573676603587e-17};
    if (x >= 7.3786976294838206464e19) // 2^66: atan is pi/2 to double precision.
        return hi[3] + lo[3];
    int id = -1;
    if (x >= 0.4375)
    {
        if (x < 0.6875)
            id = 0, x = (2.0 * x - 1.0) / (2.0 + x);
        else if (x < 1.1875)
            id = 1, x = (x - 1.0) / (x + 1.0);
        else if (x < 2.4375)
            id = 2, x = (x - 1.5) / (1.0 + 1.5 * x);
        else
            id = 3, x = -1.0 / x;
    }
    const double z = x * x;
    const double w = z * z;
    const double s1 = z * (3.33333333333329318027e-01 +
                           w * (1.42857142725034663711e-01 +
                                w * (9.09088713343650656196e-02 +
                                     w * (6.66107313738753120669e-02 + w * (4.97687799461593236017e-02 + w * 1.62858201153657823623e-02)))));
    const double s2 = w * (-1.99999999998764832476e-01 +
                           w * (-1.11111104054623557880e-01 +
                                w * (-7.69187620504482999495e-02 + w * (-5.83357013379057348645e-02 + w * -3.65315727442169155270e-02))));
    if (id < 0)
        return x - x * (s1 + s2);
    return hi[id] - ((x * (s1 + s2) - lo[id]) - x);
}

// log(m) for m in [sqrt(1/2), sqrt(2)) plus k*ln2 (fdlibm e_log.c).
inline double logScaled(double m, int k)
{
    const double f = m - 1.0;
    const double s = f / (2.0 + f);
    const double z = s * s;
    const double w = z * z;
    const double t1 = w * (3.999999999940941908e-01 + w * (2.222219843214978396e-01 + w * 1.531383769920937332e-01));
    const double t2 =
        z * (6.666666666666735130e-01 + w * (2.857142874366239149e-01 + w * (1.818357216161805012e-01 + w * 1.479819860511658591e-01)));
    const double hfsq = 0.5 * f * f;
    const double dk = double(k);
    return dk * 6.93147180369123816490e-01 - ((hfsq - (s * (hfsq + (t1 + t2)) + dk * 1.90821492927058770002e-10)) - f);
}

// m in [sqrt(1/2), sqrt(2)) and k with x = m * 2^k, for finite x > 0.
inline double split(double x, int& k)
{
    double m = std::frexp(x, &k); // [0.5, 1)
    if (m < 7.07106781186547524401e-01)
        m *= 2.0, --k;
    return m;
}
} // namespace detail

inline double sin(double x)
{
    if (!std::isfinite(x))
        return std::numeric_limits<double>::quiet_NaN();
    int q = 0;
    const double r = detail::reduce(x, q);
    switch (q)
    {
    case 0: return detail::kernelSin(r);
    case 1: return detail::kernelCos(r);
    case 2: return -detail::kernelSin(r);
    default: return -detail::kernelCos(r);
    }
}

inline double cos(double x)
{
    if (!std::isfinite(x))
        return std::numeric_limits<double>::quiet_NaN();
    int q = 0;
    const double r = detail::reduce(x, q);
    switch (q)
    {
    case 0: return detail::kernelCos(r);
    case 1: return -detail::kernelSin(r);
    case 2: return -detail::kernelCos(r);
    default: return detail::kernelSin(r);
    }
}

inline double tan(double x) { return sin(x) / cos(x); }

inline double atan(double x) { return x < 0 ? -detail::atanPositive(-x) : detail::atanPositive(x); }

// As std::atan2, except that a signed zero y gives +0 or +pi.
inline double atan2(double y, double x)
{
    if (std::isnan(x) || std::isnan(y))
        return std::numeric_limits<double>::quiet_NaN();
    if (x == 0)
        return y > 0 ? 0.5 * kPi : y < 0 ? -0.5 * kPi : 0.0;
    if (y == 0)
        return x > 0 ? 0.0 : kPi;
    double t;
    if (std::isinf(x) || std::isinf(y))
        t = std::isinf(x) ? (std::isinf(y) ? 0.25 * kPi : 0.0) : 0.5 * kPi;
    else
        t = detail::atanPositive(std::fabs(y / x));
    const double r = x > 0 ? t : kPi - (t - 1.2246467991473531772e-16);
    return y < 0 ? -r : r;
}

inline double exp(double x)
{
    if (std::isnan(x))
        return x;
    if (x > 709.782712893383973096)
        return std::numeric_limits<double>::infinity();
    if (x < -745.13321910194110842)
        return 0.0;
    const double k = std::floor(x * 1.44269504088896338700e+00 + 0.5);
    const double hi = x - k * 6.93147180369123816490e-01;
    const double lo = k * 1.90821492927058770002e-10;
    const double r = hi - lo;
    const double t = r * r;
    const double c =
        r - t * (1.66666666666666019037e-01 +
                 t * (-2.77777777770155933842e-03 +
                      t * (6.61375632143793436117e-05 + t * (-1.65339022054652515390e-06 + t * 4.13813679705723846039e-08))));
    const double y = 1.0 - ((lo - (r * c) / (2.0 - c)) - hi);
    return std::ldexp(y, int(k));
}

inline double log(double x)
{
    if (std::isnan(x) || x < 0)
        return std::numeric_limits<double>::quiet_NaN();
    if (x == 0)
        return -std::numeric_limits<double>::infinity();
    if (std::isinf(x))
        return x;
    int k = 0;
    const double m = detail::split(x, k);
    return detail::logScaled(m, k);
}

// Exact at powers of two.
inline double log2(double x)
{
    if (!(x > 0) || std::isinf(x))
        return log(x);
    int k = 0;
    const double m = detail::split(x, k);
    return double(k) + detail::logScaled(m, 0) * 1.44269504088896338700e+00;
}

inline double log1p(double x)
{
    const double u = 1.0 + x;
    if (u == 1.0)
        return x;
    if (std::isinf(u))
        return u;
    return log(u) * (x / (u - 1.0));
}

// exp(y*log(x)), with exact answers for the special cases callers rely on and small integer powers by
// squaring. Relative error grows
// with |y*log(x)|: about 1e-15 for results near 1, 1e-13 near 1e±30.
inline double pow(double x, double y)
{
    if (y == 0 || x == 1)
        return 1.0;
    if (std::isnan(x) || std::isnan(y))
        return std::numeric_limits<double>::quiet_NaN();
    if (y == 1)
        return x;
    if (y == 2)
        return x * x;
    if (y == 0.5 && x >= 0)
        return std::sqrt(x);
    if (x == 0)
        return y > 0 ? 0.0 : std::numeric_limits<double>::infinity();
    if (std::floor(y) == y && std::fabs(y) <= 64)
    {
        // Small integer powers by squaring: exact when the result is representable.
        double base = x, result = 1.0;
        for (int n = int(std::fabs(y)); n; n >>= 1, base *= base)
            if (n & 1)
                result *= base;
        return y < 0 ? 1.0 / result : result;
    }
    if (x < 0)
    {
        if (std::floor(y) != y)
            return std::numeric_limits<double>::quiet_NaN();
        const double mag = exp(y * log(-x));
        return std::fmod(std::fabs(y), 2.0) == 1.0 ? -mag : mag;
    }
    return exp(y * log(x));
}

// sqrt(a*a + b*b), scaled to avoid overflow and underflow.
inline double hypot(double a, double b)
{
    a = std::fabs(a), b = std::fabs(b);
    if (std::isinf(a) || std::isinf(b))
        return std::numeric_limits<double>::infinity();
    const double big = a > b ? a : b;
    if (big == 0 || std::isnan(big))
        return a + b;
    if (big > 1e150 || big < 1e-150)
    {
        const double sa = a / big, sb = b / big;
        return big * std::sqrt(sa * sa + sb * sb);
    }
    return std::sqrt(a * a + b * b);
}

// A digest of every function's bits over a fixed set of inputs. See kGoldenHash.
inline uint64_t goldenHash()
{
    uint64_t h = 0xcbf29ce484222325ull;
    auto mix = [&h](double v) {
        uint64_t bits;
        std::memcpy(&bits, &v, sizeof bits);
        h = (h ^ bits) * 0x100000001b3ull;
    };
    for (int i = -2000; i <= 2000; ++i)
    {
        const double t = i * 0.0137;           // About ±27: several turns.
        const double wide = i * 811.07;        // About ±1.6e6: the edge of exact reduction.
        const double pos = 1e-6 + (i + 2000) * 0.00731; // (0, 29]
        mix(sin(t)), mix(cos(t)), mix(sin(wide)), mix(cos(wide)), mix(tan(t * 0.05));
        mix(atan2(t, 3.1 - t * 0.2)), mix(atan(t * t));
        mix(exp(t)), mix(exp(-t * 20)), mix(log(pos)), mix(log2(pos * 1000)), mix(log1p(pos * 1e-3 - 0.5e-3));
        mix(pow(pos * 0.03, 1.42)), mix(pow(pos, -0.75)), mix(hypot(t, wide * 1e-3));
    }
    return h;
}

// Update together with any change to the functions above; every platform must reproduce it.
inline constexpr uint64_t kGoldenHash = 0xfd48fa16301c7b24ull;

} // namespace genfield::dm

GENFIELD_EXACT_END
