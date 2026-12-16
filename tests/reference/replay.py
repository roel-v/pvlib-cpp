"""Translate recorded 0.16.1 pytest calculations into offline native checks."""

import csv
import json
import sys
from collections import Counter
from datetime import UTC, datetime
from pathlib import Path

import numpy as np
import pvlib
from state_cases import assertions

assert pvlib.__version__ == "0.16.1"

source, dest = map(Path, sys.argv[1:])
dest.mkdir()
cases, calls = [
    json.loads((source / (f + ".json")).read_text(encoding="utf8"))
    for f in ("cases", "calls")
]
assert Counter(cases.values()) == {
    "passed": 1477,
    "remote": 93,
    "skipped": 55,
    "xfail": 2,
}
root = Path(__file__).resolve().parents[2]
with (root / "docs/inventory/native.tsv").open(encoding="utf8") as file:
    api = {r["symbol"]: r["cpp"] for r in csv.DictReader(file, delimiter="\t")}

# These functions have positional scalar arguments in upstream order.
allowed = {
    "sapm",
    "spectral_factor_sapm",
    "sapm_effective_irradiance",
    "sandia",
    "adr",
    "marion_diffuse",
    "get_solarposition",
    "sun_rise_set_transit_spa",
    "spa_python",
    "ephemeris",
    "nrel_earthsun_distance",
    "cosd",
    "sind",
    "tand",
    "asind",
    "acosd",
    "atand",
    "pres2alt",
    "alt2pres",
    "get_absolute_airmass",
    "get_relative_airmass",
    "gueymard94_pw",
    "rh_from_tdew",
    "tdew_from_rh",
    "bird_hulstrom80_aod_bb",
    "kasten96_lt",
    "angstrom_aod_at_lambda",
    "angstrom_alpha",
    "windspeed_powerlaw",
    "inland_water_dvoracek",
    "aoi",
    "aoi_projection",
    "beam_component",
    "isotropic",
    "get_ground_diffuse",
    "klucher",
    "haydavies",
    "reindl",
    "king",
    "clearsky_index",
    "clearness_index",
    "clearness_index_zenith_independent",
    "diffuse_par_spitters",
    "dni",
    "perez",
    "perez_driesse",
    "get_total_irradiance",
    "get_sky_diffuse",
    "poa_components",
    "campbell_norman",
    "complete_irradiance",
    "erbs",
    "erbs_driesse",
    "disc",
    "boland",
    "orgill_hollands",
    "louche",
    "get_extra_radiation",
    "ineichen",
    "haurwitz",
    "simplified_solis",
    "bird",
    "ashrae",
    "physical",
    "martin_ruiz",
    "schlick",
    "martin_ruiz_diffuse",
    "schlick_diffuse",
    "interp",
    "pvwatts",
    "simple_efficiency",
    "sapm_module",
    "sapm_cell_from_module",
    "sapm_cell",
    "pvsyst_cell",
    "faiman",
    "faiman_rad",
    "ross",
    "noct_sam",
    "generic_linear",
    "pvwatts_dc",
    "pvwatts_losses",
    "dc_ohms_from_percent",
    "dc_ohmic_losses",
    "calcparams_cec",
    "calcparams_desoto",
    "calcparams_pvsyst",
    "i_from_v",
    "v_from_i",
    "singlediode",
    "max_power_point",
    "estimate_voc",
    "bishop88",
    "bishop88_i_from_v",
    "bishop88_v_from_i",
    "bishop88_mpp",
    "batzelis",
    "pvefficiency_adr",
    "huld",
    "masking_angle",
    "ground_angle",
    "masking_angle_passias",
    "sky_diffuse_passias",
    "projected_solar_zenith_angle",
    "shaded_fraction1d",
    "direct_martinez",
    "singleaxis",
    "calc_axis_tilt",
    "calc_cross_axis_tilt",
    "calc_surface_orientation",
    "equation_of_time_spencer71",
    "equation_of_time_pvcdrom",
    "declination_spencer71",
    "declination_cooper69",
    "solar_zenith_analytical",
    "solar_azimuth_analytical",
    "vf_ground_sky_2d",
    "vf_row_sky_2d",
    "vf_row_ground_2d",
    "vf_row_sky_2d_integ",
    "vf_row_ground_2d_integ",
    "get_irradiance_poa",
    "get_irradiance",
    "spectral_factor_firstsolar",
    "spectral_factor_pvspec",
    "spectral_factor_jrc",
    "spectral_factor_polo",
    "spectral_factor_caballero",
}


def literal(x):
    if x is None:
        return "std::nullopt"
    if isinstance(x, str):
        return json.dumps(x)
    if isinstance(x, (list, tuple)):
        return "{" + ",".join(map(literal, x)) + "}"
    if isinstance(x, (bool, np.bool_)):
        return str(bool(x)).lower()
    if isinstance(x, (int, np.integer)) and abs(int(x)) < 2147483647:
        return str(x)
    v = float(x)
    if np.isnan(v):
        return "missing"
    if np.isinf(v):
        return "-infinity" if v < 0 else "infinity"
    return repr(v)


def translate(key, a, value):
    name = key.split(".")[-1]
    cpp = api.get(key)
    if (
        any(p[0].isupper() for p in key.split("."))
        or not cpp
        or (name not in allowed and not key.startswith("pvlib.spa."))
    ):
        return
    if name in (
        "solar_position",
        "transit_sunrise_sunset",
        "solar_position_numpy",
        "solar_position_numba",
        "solar_position_loop",
        "longitude_obliquity_nutation",
    ):
        return
    # Only non-void APIs exercised under pytest.raises in the pinned source.
    reject = value is None
    if reject:
        if (
            name
            not in [
                "inland_water_dvoracek",
                "get_relative_airmass",
                "windspeed_powerlaw",
                "martin_ruiz",
                "interp",
                "marion_diffuse",
                "get_extra_radiation",
                "get_ground_diffuse",
                "get_sky_diffuse",
                "get_total_irradiance",
                "huld",
                "ross",
                "noct_sam",
                "spectral_factor_firstsolar",
                "spectral_factor_pvspec",
                "spectral_factor_jrc",
                "spectral_factor_caballero",
                "spectral_factor_polo",
            ]
            and "ants2d" not in key
        ):
            return
        value = {"poa_global": 0} if name == "get_total_irradiance" else 0
    if name == "marion_diffuse":
        a.update(a.pop("_kwargs"))
    suffix = ""
    if "ants2d" in key:
        if (
            a["row_segments"] != 1
            or not isinstance(a["ground_segments"], int)
            or (not reject and not isinstance(value, dict))
        ):
            return
        if isinstance(a["albedo"], list) and len(a["albedo"]) != 1:
            return
        a.pop("return_ground_components")
        if a["dni_extra"] is None and not reject and a["model"] != "isotropic":
            # The upstream ants_params DatetimeIndex is June 1, 2019.
            assert "test_get_irradiance_airmass_dniextra" in node
            a["dni_extra"] = float(pvlib.irradiance.get_extra_radiation(152))
        suffix = "" if reject else ".rows.at(0)"
    if name in ("get_irradiance", "get_irradiance_poa") and not isinstance(
        a["model"], str
    ):
        a["model"] = "isotropic"
    if name == "get_solarposition":
        options = a.pop("_kwargs")
        if options.get("delta_t", 67) is None or a["method"] not in (
            "nrel_numpy",
            "ephemeris",
        ):
            return
        if not isinstance(a["time"], dict):
            return
        a["time"] = a["time"]["utc"]
        method = a.pop("method")
        if a["altitude"] is None and a["pressure"] is None:
            a["pressure"] = 101325.0
        if a["altitude"] is None:
            a["altitude"] = (
                0
                if a["pressure"] is None
                else float(pvlib.atmosphere.pres2alt(a["pressure"]))
            )
        if a["pressure"] is None:
            a["pressure"] = float(pvlib.atmosphere.alt2pres(a["altitude"]))
        if method == "ephemeris":
            del a["altitude"]
            cpp = "pvlib::solarposition::ephemeris"
        else:
            cpp = "pvlib::solarposition::spa_python"
            a["delta_t"] = options.get("delta_t", 67)
    if name == "sun_rise_set_transit_spa":
        if a["delta_t"] is None or not isinstance(a["times"], dict):
            return
        cpp = "local_events"
        a["offset"] = a["times"]["offset"]
        a["times"] = a["times"]["utc"]
        del a["how"], a["numthreads"]
    if name in ("spa_python", "ephemeris", "nrel_earthsun_distance"):
        if not isinstance(a["time"], dict) or a.get("delta_t", 67) is None:
            return
        a["time"] = a["time"]["utc"]
        for k in ("how", "numthreads"):
            a.pop(k, None)
        if name == "spa_python" and not a["atmos_refract"]:
            a["atmos_refract"] = 0.5667
    if name in ("vf_ground_sky_2d", "vf_row_ground_2d_integ"):
        value = np.squeeze(value)
    if name == "get_ground_diffuse" and a.get("surface_type") is None:
        a.pop("surface_type", None)
    if name == "huld":
        if a["k"] is None:
            if a["cell_type"] is None:
                return  # Neither overload accepts a missing coefficient set and cell type.
            del a["k"]
        else:
            del a["cell_type"], a["k_version"]
    if name == "earthsun_distance":
        a.pop("numthreads", None)
    if name == "get_sky_diffuse" and a.get("return_components"):
        cpp = "pvlib::irradiance::sky_components"
    if name in (
        "perez",
        "perez_driesse",
        "haydavies",
        "isotropic",
        "klucher",
        "reindl",
        "king",
    ) and isinstance(value, dict):
        value = value["poa_sky_diffuse"]
    if name == "haurwitz":
        value = value["ghi"]
    if name.startswith("calcparams_"):
        value = dict(zip(("il", "i0", "rs", "rsh", "a"), value, strict=True))
    if name.startswith("bishop88"):
        if a.get("method_kwargs"):
            return
        if name in ("bishop88", "bishop88_mpp"):
            value = dict(zip(["i", "v", "p", "di", "dv", "didv", "dpdv", "d2p"], value))
    if name == "get_total_irradiance":
        value = {
            k: v
            for k, v in value.items()
            if k
            in [
                "poa_global",
                "poa_direct",
                "poa_diffuse",
                "poa_sky_diffuse",
                "poa_ground_diffuse",
            ]
        }
    for k in (
        "return_components",
        "diffuse_components",
        "gradients",
        "method_kwargs",
        "npoints",
        "vectorize",
    ):
        a.pop(k, None)
    if "datetime_or_doy" in a and isinstance(a["datetime_or_doy"], dict):
        dt = [datetime.fromtimestamp(x, UTC) for x in a["datetime_or_doy"]["utc"]]
        a["datetime_or_doy"] = [t.timetuple().tm_yday for t in dt]
        if name == "get_extra_radiation" and a["method"].lower() == "nrel":
            a["epoch_year"] = [t.year for t in dt]
            a["datetime_or_doy"] = [
                1
                + (
                    t
                    - t.replace(
                        month=1, day=1, hour=0, minute=0, second=0, microsecond=0
                    )
                ).total_seconds()
                / 86400
                for t in dt
            ]
    if name == "get_extra_radiation" and a["method"].lower() == "pyephem":
        return
    if (
        name.startswith("spectral_factor_")
        and "coefficients" in a
        and a["coefficients"] is None
    ):
        a["coefficients"] = []
    fixed = {
        k: literal(v)
        for k, v in a.items()
        if k in ("coeff", "theta_ref", "iam_ref", "coefficients")
        or k in ("k", "max_angle")
        and isinstance(v, list)
    }
    if "module" in a:
        m = a["module"]
        if key == "pvlib.iam.sapm":
            fixed["module"] = literal([m["B" + str(i)] for i in range(6)])
        else:
            fixed["module"] = (
                "{"
                + ",".join(
                    "{" + literal(k) + "," + literal(v) + "}"
                    for k, v in sorted(m.items())
                    if isinstance(v, (int, float))
                )
                + "}"
            )
    if "inverter" in a:
        params = (
            "Paco Pdco Vdco Pso C0 C1 C2 C3 Pnt"
            if name == "sandia"
            else "Pacmax Pnom Vnom Vmin Vmax Vdcmax MPPTHi MPPTLow Pnt ADRCoefficients"
        )
        fixed["inverter"] = literal([a["inverter"][k] for k in params.split()])
    if "max_angle" in fixed:
        fixed["max_angle"] = "std::array<double,2>" + fixed["max_angle"]
    fields = value if isinstance(value, dict) else {"": value}
    if not fields or any(not k.replace("_", "").isalnum() for k in fields if k):
        return
    vals = [v for k, v in a.items() if k not in fixed] + list(fields.values())
    if any(isinstance(v, dict) for v in vals):
        return
    try:
        arrays = np.broadcast_arrays(*vals)
    except ValueError:
        return
    if not arrays or not arrays[0].size:
        return
    size = arrays[0].size
    for i in np.unique(np.linspace(0, size - 1, min(17, size), dtype=int)):
        data = iter(x.flat[i] for x in arrays)
        args = [fixed[k] if k in fixed else literal(next(data)) for k in a]
        expected = [(k, literal(next(data))) for k in fields]
        yield cpp + "(" + ",".join(args) + ")" + suffix, expected


def two_array_call(a, result):
    # test_pvsystem.two_array_system uses three hourly timestamps for valid cases.
    # A tuple of scalars in the invalid cases denotes explicit per-array input.
    count = 3 if result is not None else 1

    def series(value, shared):
        if not isinstance(value, list):
            return (
                "Values" + literal([value])
                if shared
                else "ArraySeries" + literal([[value]])
            )
        if count == 1:
            value = [[x] for x in value]
        return ("ArraySeries" if isinstance(value[0], list) else "Values") + literal(
            value
        )

    params = [
        literal([3600 * i for i in range(count)]),
        series(a["poa_global"], False),
        series(a["temp_air"], True),
        series(a["wind_speed"], True),
        literal(a["model"]),
    ]
    return "pair_system().get_cell_temperature_series(" + ",".join(params) + ")"


def series_call(key, a, v, node):
    if v is None or key not in api:
        return
    name = key.split(".")[-1]
    fn = api[key]
    if name in ("fully_covered_nrel", "coverage_nrel") and "_clock" in a:
        args = [a["_clock"]]
        for k, x in a.items():
            if k == "_clock":
                continue
            if k == "snow_depth" and x is None:
                x = []
            if k == "surface_tilt" and not isinstance(x, list):
                x = [x]
            args.append(x)
        return fn + "(" + ",".join(map(literal, args)) + ")", v
    if name == "prilliman" and "_clock" in a:
        step = np.diff(a["_clock"]) / 60
        assert np.all(step == step[0])
        args = [a["temp_cell"], a["wind_speed"], step[0], a["unit_mass"]]
        if a["coefficients"] is not None:
            args.append(a["coefficients"])
        return fn + "(" + ",".join(map(literal, args)) + ")", v
    if name == "fuentes" and "_clock" in a and len(v) <= 24:
        fields = ["_clock", "poa_global", "temp_air", "wind_speed"]
        weather = list(zip(*(a[k] for k in fields), strict=True))
        args = [weather] + [x for k, x in a.items() if k not in fields]
        return fn + "(" + ",".join(map(literal, args)) + ")", v
    if name == "get_example_spectral_response":
        return fn + "(" + literal(a["wavelength"] or []) + ").values", v
    if name in ("qe_to_sr", "sr_to_qe") and node.startswith(
        "tests/spectrum/test_response.py"
    ):
        wavelengths = a["wavelength"] or list(range(300, 1051, 50))
        data = a[name[:2]]
        return fn + "(" + literal([wavelengths, data]) + "," + literal(
            a["normalize"]
        ) + ").values", v
    if name == "latlon_to_xy":
        points = np.atleast_2d(a["coordinates"]).tolist()
        return "xy(" + literal(points) + ")", np.ravel(v).tolist()
    if name in ("loss_townsend", "dc_loss_nrel"):
        return fn + "(" + ",".join(map(literal, a.values())) + ")", v
    if name == "normalize_max2one" and isinstance(v, list) and np.ndim(v) == 1:
        return fn + "(std::vector<double>" + literal(a["a"]) + "," + literal(
            a["pandas"]
        ) + ")", v
    if name in ("dirint", "dirindex"):
        days = [
            datetime.fromtimestamp(x, UTC).timetuple().tm_yday
            for x in a["times"]["utc"]
        ]
        inputs = np.broadcast_arrays(
            days,
            a["ghi"],
            a.get("solar_zenith", a.get("zenith")),
            a["pressure"],
            a["temp_dew"],
            a.get("ghi_clear", 0),
            a.get("dni_clear", 0),
        )
        data = literal(list(zip(*inputs)))
        config = [a[k] for k in ("use_delta_kt_prime", "min_cos_zenith", "max_zenith")]
        return fn + "(" + data + "," + ",".join(map(literal, config)) + ")", v
    if name == "detect_clearsky":
        ticks = a["times"]["utc"] if a["times"] is not None else a["_clock"]
        step = (ticks[1] - ticks[0]) / 60
        assert np.all(np.diff(ticks) == step * 60)
        limits = [
            a[k]
            for k in (
                "window_length",
                "mean_diff",
                "max_diff",
                "lower_line_length",
                "upper_line_length",
                "var_diff",
                "slope_dev",
            )
        ]
        args = [
            a["measured"],
            a["clearsky"],
            step,
            a["infer_limits"],
            limits,
            a["max_iterations"],
        ]
        return fn + "(" + ",".join(map(literal, args)) + ").samples", v[0] if a[
            "return_components"
        ] else v


ledger = ["node\toutcome\tnative_checks\treplayed_calls\tobserved_calls\treplay_scope"]
rows = []
total = 0
for node, status in sorted(cases.items()):
    checks = []
    sequence_count = 0
    groups = {}
    names = set()
    observed = calls.get(node, {})
    if status == "passed":
        for key, entries in sorted(
            observed.items(), key=lambda x: (x[0].startswith("@"), x[0])
        ):
            if key.startswith("@") and (checks or groups):
                break
            for args, result in entries:
                if key.startswith("@") and len(checks) > 60:
                    break
                if (
                    key == "pvlib.tools.normalize_max2one"
                    and isinstance(result, (dict, list))
                    and (isinstance(result, dict) or np.ndim(result) == 2)
                ):
                    for i in result if isinstance(result, dict) else range(len(result)):
                        expr, values = series_call(
                            key,
                            {"a": args["a"][i], "pandas": args["pandas"]},
                            result[i],
                            node,
                        )
                        sequence_count += len(values)
                        checks.append(
                            f'check_series("{key}",{expr},{literal(values)});'
                        )
                    names.add(key)
                    continue
                if (
                    key == "@pvlib.pvsystem.PVSystem.get_cell_temperature"
                    and "::test_PVSystem_multi_array_celltemp_" in node
                ):
                    expr = two_array_call(args, result)
                    names.add(key[1:])
                    if result is None:
                        checks.append(
                            f'check_rejection("{key[1:]}",[&]{{ (void){expr}; }});'
                        )
                    else:
                        checks.append("{const auto pair=" + expr + ";")
                        for i, series in enumerate(result):
                            sequence_count += len(series)
                            checks.append(
                                f'check_series("{key[1:]}",pair.at({i}),{literal(series)});'
                            )
                        checks.append("}")
                    continue
                sequence = series_call(key, args, result, node)
                if sequence:
                    expr, values = sequence
                    names.add(key)
                    sequence_count += len(values)
                    checks.append(f'check_series("{key}",{expr},{literal(values)});')
                    continue
                for expr, fields in translate(key.lstrip("@"), dict(args), result):
                    names.add(key)
                    if result is None:
                        checks.append(
                            'check_rejection("' + key + '",[&]{ (void)' + expr + "; });"
                        )
                        continue
                    if (
                        key.endswith((".i_from_v", ".v_from_i"))
                        and expr.count(",") == 6
                    ):
                        fn, params = expr[:-1].split("(")
                        data, method = params.rsplit(",", 1)
                        if method.startswith('"'):
                            groups.setdefault((key, fn, method), []).append(
                                "{" + data + "," + fields[0][1] + "},"
                            )
                            continue
                    checks.append("{const auto v=" + expr + ";")
                    for field, expected in fields:
                        member = "." + field if field else ""
                        checks.append(
                            f'check_node("{key}{member}",v{member},{expected});'
                        )
                    checks.append("}")
    manual = assertions(node) if status == "passed" else []
    checks.extend(manual)
    n = sum(c.startswith(("check_node", "check_rejection")) for c in checks)
    n += sequence_count
    for (key, fn, method), points in groups.items():
        n += len(points)
        checks.extend(
            [
                "{static const double points[][7]={",
                *points,
                "};",
                'for(const auto &p:points) check_node("'
                + key
                + '",'
                + fn
                + "(p[0],p[1],p[2],p[3],p[4],p[5],"
                + method
                + "),p[6]);}",
            ]
        )
    if n:
        rows.append("node(" + literal(node) + ");")
        rows.extend(checks)
        total += n
    scope = status
    if status == "passed":
        scope = (
            ("indirect" if all(x.startswith("@") for x in names) else "direct")
            if n
            else (
                "no observed public call"
                if not observed
                else "no serialized call"
                if not any(observed.values())
                else "unmapped"
            )
        )
    if manual:
        scope = "manual"
        names.add("state_cases." + node.split("::")[-1])
    ledger.append(
        "\t".join(
            [
                node,
                status,
                str(n),
                ",".join(sorted(names)),
                ",".join(sorted(observed)) or "-",
                scope,
            ]
        )
    )
blocks = []
body = []
for line in rows:
    if line.startswith("node(") and len(body) > 300:
        blocks.append(body)
        body = []
    body.append(line)
blocks.append(body)
rows = []
for i, block in enumerate(blocks):
    rows.extend([f"void block{i}() {{", *block, "}"])
rows += (
    ["int replay() {"]
    + [f"block{i}();" for i in range(len(blocks))]
    + [f"return finish({total});", "}"]
)
for name, lines in [("cases.inc", rows), ("nodes.tsv", ledger)]:
    (dest / name).write_bytes(("\n".join(lines) + "\n").encode("utf8"))
print(total, "comparisons", sum(s.startswith("node(") for s in rows), "nodes")
