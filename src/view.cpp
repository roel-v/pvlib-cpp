// From pvlib-python 0.16.1 bifacial/utils.py and loss_models.py. See LICENSE.pvlib.
#include <pvlib/bifacial.hpp>
#include <pvlib/tools.hpp>
#include <pvlib/irradiance.hpp>
#include <pvlib/tracking.hpp>
#include <cmath>
#include <limits>
#include <algorithm>
#include <stdexcept>
namespace pvlib::bifacial {
using tools::cosd;
using tools::sind;
namespace {
struct Point {
    double x, y;
};
double distance(Point a, Point b) {
    // Match pvlib's squared distances before subtracting nearly equal string lengths.
    const double dx = a.x - b.x, dy = a.y - b.y;
    const double squared = dx * dx + dy * dy;
    // Keep the scaled calculation for extreme coordinate ranges.
    return std::isnormal(squared) ? std::sqrt(squared) : std::hypot(dx, dy);
}
double angle(Point a, Point b) { return std::atan2(b.y - a.y, b.x - a.x); }
double strings(Point a, Point b, Point c, Point d, Point left, Point right) {
    auto path = [&](Point p, Point q) {
        double ray = angle(p, q);
        if (angle(p, right) - ray > 1e-8)
            return distance(p, right) + distance(right, q);
        if (ray - angle(p, left) > 1e-8)
            return distance(p, left) + distance(left, q);
        return distance(p, q);
    };
    return path(a, c) + path(b, d) - (path(b, c) + path(a, d));
}
double poly(double t, double g, double x, int sign) {
    double a = 1 / g;
    return std::sqrt(a * a + 2 * sign * a * cosd(t) * x + x * x);
}
} // namespace
double vf_ground_sky_2d(double t, double g, double x, double pitch, double h, int n) {
    double w = g * pitch / 2, dx = w * cosd(t), dy = w * sind(t), prev = 0, sum = 0;
    for (int k = -n; k <= n + 1; ++k) {
        double d = (k - x) * pitch, a = std::atan2(h + dy, d + dx), b = std::atan2(h - dy, d - dx);
        if (k != -n)
            sum += std::max(std::cos(std::max(a, b)) - prev, 0.);
        prev = std::cos(std::min(a, b));
    }
    return sum / 2;
}
double vf_ground_sky_2d_integ(double t, double g, double h, double pitch, int n, double g0,
                              double g1) {
    double dx = pitch * g * cosd(t) / 2, dy = pitch * g * sind(t) / 2, sign = (t > 0) - (t < 0),
           sum = 0;
    Point a{g0 * pitch, 0}, b{g1 * pitch, 0};
    for (int k = -n; k <= n; ++k) {
        Point c{(k + 1) * pitch + sign * dx, h + sign * dy}, d{c.x - pitch, c.y};
        Point first{k * pitch - dx, h - dy}, last{k * pitch + dx, h + dy};
        auto left = angle(a, first) > angle(a, last) ? last : first;
        first.x += pitch;
        last.x += pitch;
        auto right = angle(b, first) > angle(b, last) ? first : last;
        sum += std::max(.5 * (1 / ((g1 - g0) * pitch)) * strings(a, b, c, d, left, right), 0.);
    }
    return sum;
}
double vf_row_ground_2d(double t, double g, double x) {
    return .5 * (1 - (cosd(t) / g + x) / poly(t, g, x, 1));
}
double vf_row_sky_2d(double t, double g, double x) {
    return .5 * (1 + (cosd(t) / g - (1 - x)) / poly(t, g, 1 - x, -1));
}
double vf_row_sky_2d_integ(double t, double g, double x, double y) {
    if (t < 0) {
        std::swap(x, y);
        x = 1 - x;
        y = 1 - y;
    }
    double u = std::abs(y - x);
    return u < 1e-6 ? vf_row_sky_2d(t, g, x)
                    : .5 * (1 + (poly(t, g, 1 - y, -1) - poly(t, g, 1 - x, -1)) / u);
}
static double row_ground(double t, double g, std::optional<double> height,
                         std::optional<double> pitch, double x, double y, int n, double g0,
                         double g1, bool full) {
    if (full && g0 == 0 && g1 == 1 && x == 0 && y == 1) {
        height = 1;
        pitch = 1 / g;
    }
    if (!height || !pitch)
        throw std::invalid_argument("Provide height and pitch for segmented rows");
    if (std::abs(t) == 180)
        t = std::copysign(179.9999, t);
    double h = *height, p = *pitch, w = p * g, dx = w * cosd(t), dy = w * sind(t);
    Point right{-p - .5001 * dx, h - .5001 * std::abs(dy)}, left{right.x + p, right.y};
    if (t < 0) {
        std::swap(left.x, right.x);
        left.x = -left.x;
        right.x = -right.x;
    }
    Point a{(x - .5) * dx, h + (x - .5) * dy}, b{(y - .5) * dx, h + (y - .5) * dy};
    double sum = 0;
    for (int k = -n; k < n; ++k)
        sum += std::max(strings(a, b, {(k + g0) * p, 0}, {(k + g1) * p, 0}, left, right) /
                            (2 * (y - x) * w),
                        0.);
    return sum;
}
double vf_row_ground_2d_integ(double t, double g, std::optional<double> height,
                              std::optional<double> pitch, double x, double y, int n, double g0,
                              double g1) {
    return row_ground(t, g, height, pitch, x, y, n, g0, g1, true);
}
double power_mismatch_deline(double r, const std::vector<double> &c, std::optional<double> ff,
                             double ref) {
    double y = 0;
    for (auto i = c.rbegin(); i != c.rend(); ++i)
        y = y * r + *i;
    return ff && *ff ? y * *ff / ref : y;
}

namespace {
double unshaded(double t, double phi, double g, double h, double pitch, int n, double lo,
                double hi) {
    if (std::abs(phi) > 85)
        return 0;
    double w = pitch * g / 2, dx = w * cosd(t), dy = w * sind(t), s = tools::tand(phi);
    double a = lo * pitch, b = hi * pitch, shade = 0;
    for (int k = -n; k <= n + 1; ++k) {
        double l = k * pitch - dx + (h - dy) * s, r = k * pitch + dx + (h + dy) * s;
        if (l > r)
            std::swap(l, r);
        if (std::isnan(l) || std::isnan(r))
            return 0;
        shade += std::max(0., std::min(b, r) - std::max(a, l)) / (b - a);
    }
    return 1 - std::clamp(shade, 0., 1.);
}
void circumsolar(double &dni, double &dhi, double z, double az, std::string_view model,
                 std::optional<double> extra, std::optional<double> am) {
    if (model == "isotropic")
        return;
    if (!extra || (model != "haydavies" && model != "perez" && model != "perez-driesse"))
        throw std::invalid_argument("Check diffuse model or extra irradiance");
    auto flux = [&](double t, double a) {
        return irradiance::sky_components(t, a, z, az, dni, 0, dhi, extra, am, model)
            .poa_circumsolar;
    };
    double horiz = flux(0, 180), normal = flux(z, az);
    dhi -= horiz;
    dni += normal;
}
Row pair_sides(Side a, Side b) {
    return {a.poa_global,         a.poa_direct,      a.poa_diffuse,        a.poa_sky_diffuse,
            a.poa_ground_diffuse, a.shaded_fraction, b.poa_global,         b.poa_direct,
            b.poa_diffuse,        b.poa_sky_diffuse, b.poa_ground_diffuse, b.shaded_fraction};
}
int horizon(double height, double pitch, double degrees) {
    double count = std::ceil(height / (pitch * tools::tand(degrees)));
    if (!(count >= 0 && count < std::numeric_limits<int>::max() - 1))
        throw std::invalid_argument("Invalid row dimensions");
    return static_cast<int>(count);
}
} // namespace
namespace infinite_sheds {
Side get_irradiance_poa(double t, double a, double z, double az, double g, double h, double p,
                        double ghi, double dhi, double dni, double albedo, std::string_view model,
                        std::optional<double> extra, double iam) {
    if (model == "haydavies")
        circumsolar(dni, dhi, z, az, model, extra, {});
    double tanphi = cosd(az - a) * tools::tand(z), x = g * (sind(t) * tanphi + cosd(t));
    double exposed = unshaded(t, tools::atand(tanphi), g, 1, 1 / g, 10, 0, 1);
    double skyview = vf_ground_sky_2d_integ(t, g, h, p, horizon(h, p, 5));
    double f = x > 1 ? (irradiance::aoi(t, a, z, az) < 90 ? 1 - 1 / x : 1) : 0;
    double sky = dhi * vf_row_sky_2d_integ(t, g);
    double ground = albedo * (exposed * (ghi - dhi) + skyview * dhi) * vf_row_ground_2d_integ(t, g);
    double beam = irradiance::beam_component(t, a, z, az, dni) * (1 - f) * iam;
    return {beam + (sky + ground), beam, sky + ground, sky, ground, f};
}
Output get_irradiance(double t, double a, double z, double az, double g, double h, double p,
                      double ghi, double dhi, double dni, double albedo, std::string_view model,
                      std::optional<double> extra, double front, double back, double bifacial,
                      double shade, double transmission) {
    auto one = get_irradiance_poa(t, a, z, az, g, h, p, ghi, dhi, dni, albedo, model, extra, front);
    auto two = get_irradiance_poa(180 - t, std::fmod(a + 180, 360.), z, az, g, h, p, ghi, dhi, dni,
                                  albedo, model, extra, back);
    return {pair_sides(one, two),
            one.poa_global + two.poa_global * bifacial * ((1 + shade) * (1 + transmission))};
}
} // namespace infinite_sheds
namespace ants2d {
using List = std::vector<std::array<double, 2>>;
static List intervals(const Segments &segments) {
    if (auto p = std::get_if<List>(&segments))
        return *p;
    int n = std::get<int>(segments);
    if (n < 1)
        throw std::invalid_argument("Need positive segment count");
    List out;
    for (int j = 0; j < n; ++j)
        out.push_back({double(j) / n, double(j + 1) / n});
    return out;
}
static double wrap(double x) {
    x = std::fmod(x + 180, 360.);
    return (x < 0 ? x + 360 : x) - 180;
}
static Result calculate(double t, double axis, double z, double az, double g, double h, double p,
                        double ghi, double dhi, double dni, double uniform,
                        const std::vector<double> *albedo, std::string_view model,
                        std::optional<double> extra, std::optional<double> am, Segments rows,
                        Segments ground, double tilt, double slope, std::optional<int> max_rows) {
    circumsolar(dni, dhi, z, az, model, extra, am);
    double true_t = t;
    if (tilt != 0 || slope != 0) {
        double facing =
            axis + std::atan2(sind(slope), cosd(slope) * sind(tilt)) * tools::detail::degrees;
        double beta = tools::acosd(cosd(tilt) * cosd(slope));
        h *= cosd(beta);
        p /= cosd(slope);
        g *= cosd(slope);
        t = wrap(t - slope);
        ghi = dhi + dni * std::max(irradiance::aoi_projection(beta, facing, z, az), 0.);
    }
    int n = max_rows ? *max_rows : horizon(h, p, 4);
    auto patches = intervals(ground);
    if (albedo && albedo->size() != patches.size())
        throw std::invalid_argument("Expected one albedo per ground segment");
    double phi = shading::projected_solar_zenith_angle(z, az, tilt, axis) - slope;
    Result result;
    for (auto [lo, hi] : patches) {
        result.ground.push_back({unshaded(t, phi, g, h, p, n, lo, hi) * (ghi - dhi),
                                 vf_ground_sky_2d_integ(t, g, h, p, n, lo, hi) * dhi});
    }
    auto side = [&](double rotation, double actual, double lo, double hi) {
        auto [beta, facing] = tracking::calc_surface_orientation(actual, tilt, axis);
        double proj = std::max(irradiance::aoi_projection(beta, facing, z, az), 0.);
        double f = shading::shaded_fraction1d(phi, 90, 0, rotation, 1, 1 / g);
        f = std::clamp((f - (rotation < 0 ? 1 - hi : lo)) / (hi - lo), 0., 1.);
        double beam = dni * proj * (1 - f), sky = vf_row_sky_2d_integ(rotation, g, lo, hi) * dhi,
               reflected = 0;
        for (size_t j = 0; j < patches.size(); ++j) {
            auto [a, b] = patches[j];
            auto [direct, diffuse] = result.ground[j];
            reflected += row_ground(rotation, g, h, p, lo, hi, n, a, b, false) *
                         (albedo ? (*albedo)[j] : uniform) * (direct + diffuse);
        }
        return Side{beam + (sky + reflected), beam, sky + reflected, sky, reflected, f};
    };
    for (auto [lo, hi] : intervals(rows))
        result.rows.push_back(pair_sides(side(t, true_t, lo, hi),
                                         side(wrap(t + 180), wrap(true_t + 180), 1 - hi, 1 - lo)));
    return result;
}
Result get_irradiance(double t, double axis, double z, double az, double g, double h, double p,
                      double ghi, double dhi, double dni, const std::vector<double> &albedo,
                      std::string_view model, std::optional<double> extra, std::optional<double> am,
                      Segments rows, Segments ground, double tilt, double slope,
                      std::optional<int> max_rows) {
    return calculate(t, axis, z, az, g, h, p, ghi, dhi, dni, 0, &albedo, model, extra, am, rows,
                     ground, tilt, slope, max_rows);
}
Result get_irradiance(double t, double axis, double z, double az, double g, double h, double p,
                      double ghi, double dhi, double dni, double albedo, std::string_view model,
                      std::optional<double> extra, std::optional<double> am, Segments rows,
                      Segments ground, double tilt, double slope, std::optional<int> max_rows) {
    return calculate(t, axis, z, az, g, h, p, ghi, dhi, dni, albedo, nullptr, model, extra, am,
                     rows, ground, tilt, slope, max_rows);
}
} // namespace ants2d
} // namespace pvlib::bifacial
