"""State assertions adapted from pvlib-python 0.16.1 tests (LICENSE.pvlib)."""

import json


def assertions(node):
    file, _, case = node.partition("::")
    test, _, param = case.partition("[")
    param = param.rstrip("]")
    if file == "tests/test_tools.py":
        if test == "test_get_pandas_index":
            i = int(param[4])
            ptrs = (
                "nullptr"
                if i < 4
                else "&a"
                if i < 6
                else "nullptr,&a"
                if i < 8
                else "nullptr,&a,&b"
            )
            expected = "nullptr" if i < 4 else "&a"
            return [
                "{pvlib::tools::Index a{1}, b{2};",
                f'check_node("index",pvlib::tools::get_pandas_index({{{ptrs}}})=={expected},1);',
                "}",
            ]
        if test in (
            "test_datetime_to_djd",
            "test_djd_to_datetime",
            "test_localize_to_utc",
        ):
            start = [
                '{using namespace pvlib::tools;TimeZone zone("Etc/GMT+5",-18000);',
                "Civil local{1974,6,22,18,30,15},utc{1974,6,22,23,30,15};",
            ]
            if test == "test_datetime_to_djd":
                return start + [
                    'check_node("djd",datetime_to_djd(local,zone),27201.47934027778);',
                    'check_node("djd",datetime_to_djd(utc),27201.47934027778);',
                    "}",
                ]
            if test == "test_localize_to_utc":
                return start + [
                    'check_node("localize",localize_to_utc(local,zone)==localize_to_utc(utc),1);',
                    "}",
                ]
            return start + [
                "auto date=djd_to_datetime(27201.47934027778,zone);",
                'check_node("calendar",date.year==1974 && date.month==6 && date.day==22 && date.hour==18 && date.minute==30 && date.second==15,1);',
                "}",
            ]
    q = json.dumps
    if file == "tests/test_pvsystem.py":
        return system_assertions(test, param)
    if file == "tests/test_iam.py":
        return marion(test, param)
    if file == "tests/test_location.py":
        if test == "test_location_tz" and param.startswith(("-", "12-")):
            hours, zone = param.split("-Etc/")
            return [
                f'check_node("zone",Location(32.2,-111,0,{hours}).tz().name()=={q("Etc/" + zone)},1);'
            ]
        if test == "test_location_tz_update":
            return [
                "{Location site(32.2,-111,0,-11);",
                'check_node("old zone",site.tz().name()=="Etc/GMT+11",1);',
                "site.tz(7);",
                'check_node("new zone",site.tz().name()=="Etc/GMT-7",1);',
                "}",
            ]
        if case in (
            "test_location_invalid_tz[20]",
            "test_location_invalid_tz_type[-9.5]",
        ):
            return [
                f'check_rejection("zone",[]{{Location site(32.2,-111,0,{param});}});'
            ]
    if file != "tests/test_modelchain.py":
        return []
    begin = ["{auto s=selection_system();", "Location site(32.2,-111,700);"]
    if test == "test_infer_aoi_model":
        fields = {
            "ashrae": ["b"],
            "physical": ["n", "K", "L"],
            "martin_ruiz": ["a_r"],
            "sapm": [f"B{i}" for i in range(6)],
            "interp": [],
        }
        begin += ['for(auto &a:s.arrays){a.module_parameters.erase("b");']
        begin += [f"a.module_parameters[{q(k)}]=1;" for k in fields[param]]
        if param == "interp":
            begin += ["a.theta_ref={0,90};a.iam_ref={1,0};"]
        return begin + [
            "}",
            f'check_node("aoi",ModelChain(s,site).infer_aoi_model()=={q(param)},1);',
            "}",
        ]
    if test == "test_infer_temp_model":
        fields = {
            "faiman_temp": ["u0", "u1"],
            "sapm_temp": ["a", "b", "deltaT"],
            "pvsyst_temp": ["u_c", "u_v"],
            "fuentes_temp": ["noct_installed"],
            "noct_sam_temp": ["noct", "module_efficiency"],
        }
        begin += ["for(auto &a:s.arrays){a.temperature_model_parameters.clear();"]
        begin += [f"a.temperature_model_parameters[{q(k)}]=1;" for k in fields[param]]
        return begin + [
            "}",
            f'check_node("temperature",ModelChain(s,site).temperature_model()=={q(param)},1);',
            "}",
        ]
    invalid = {
        "test_ModelChain_invalid_inverter_params_arrays[adr]": 's.inverter_parameters={{"ADRCoefficients",1}};',
        "test_infer_ac_model_invalid_params": "s.inverter_parameters.clear();",
        "test_infer_aoi_model_invalid": 's.arrays[0].module_parameters.erase("b");',
        "test_infer_temp_model_invalid": "s.arrays[0].temperature_model_parameters.clear();",
        "test_infer_dc_model_incomplete": "s.arrays[0].module_parameters.clear();",
        "test_temperature_model_not_specified": "for(auto &a:s.arrays)a.temperature_model_parameters.clear();",
    }
    if case in invalid:
        return begin + [
            invalid[case],
            'check_rejection("inference",[&]{ModelChain chain(s,site);});',
            "}",
        ]
    begin += ["ModelChain chain(s,site);"]
    if test == "test_invalid_models" or test in (
        "test_dc_ohmic_not_a_model",
        "test_ac_model_not_a_model",
        "test_temperature_model_inconsistent",
    ):
        setter = {
            "test_dc_ohmic_not_a_model": "dc_ohmic_model",
            "test_ac_model_not_a_model": "ac_model",
            "test_temperature_model_inconsistent": "temperature_model",
        }.get(test, param)
        arg = "faiman" if test == "test_temperature_model_inconsistent" else "invalid"
        return begin + [
            f'check_rejection("selection",[&]{{chain.{setter}({q(arg)});}});',
            "}",
        ]
    lengths = {
        "test_prepare_inputs_weather_wrong_length": "prepare_inputs",
        "test_prepare_inputs_from_poa_wrong_number_arrays": "prepare_inputs_from_poa",
        "test_run_model_from_effective_irradiance_arrays_error": "run_model_from_effective_irradiance",
        "test_complete_irradiance_arrays_wrong_length": "complete_irradiance",
    }
    if test in lengths:
        counts = [3] if lengths[test] == "prepare_inputs" else [1, 3]
        return (
            begin
            + [
                'check_rejection("array count",[&]{chain.'
                + lengths[test]
                + "({{0,std::vector<Module>("
                + str(n)
                + ")}});});"
                for n in counts
            ]
            + ["}"]
        )
    if test in (
        "test_prepare_inputs_missing_irrad_component",
        "test_prepare_inputs_no_irradiance",
        "test_prepare_inputs_arrays_one_missing_irradiance",
        "test_prepare_inputs_from_poa_arrays_missing_column",
    ):
        if "from_poa" in test:
            begin += [
                'Module w={{"poa_global",800},{"poa_direct",700},{"poa_diffuse",100}};auto bad=w;bad.erase("poa_direct");'
            ]
            call = "prepare_inputs_from_poa"
        else:
            begin += ['Module w={{"ghi",800},{"dni",700},{"dhi",100}};auto bad=w;']
            begin += [
                "bad.clear();"
                if test == "test_prepare_inputs_no_irradiance"
                else f"bad.erase({q(param or 'dni')});"
            ]
            call = "prepare_inputs"
        return begin + [
            'check_rejection("missing column",[&]{chain.'
            + call
            + "({{0,{w,bad}}});});",
            "}",
        ]
    return []


def system_assertions(test, param):
    # Numerical and exception assertions. Python mock call counts are excluded.
    key = test.removeprefix("test_PVSystem_")
    begin = ["{pvlib::pvsystem::PVSystem s; auto &a=s.arrays[0];"]

    def check(expression, target=1, setup=""):
        return begin + [setup, f'check_node("system",{expression},{target});', "}"]

    def reject(expr, label="system"):
        return begin + [f'check_rejection("{label}",[&]{{(void){expr};}});', "}"]

    if test == "test_FixedMount_get_orientation":
        return check(
            "r.surface_tilt==20 && r.surface_azimuth==180",
            1,
            "auto r=pvlib::pvsystem::FixedMount(20,180).get_orientation(45,130);",
        )
    if key == "num_arrays":
        return check("s.num_arrays()==1 && pair_system().num_arrays()==2")
    if key == "at_least_one_array":
        return reject(
            "pvlib::pvsystem::PVSystem(std::vector<pvlib::pvsystem::Array>{})"
        )
    if key == "get_iam":
        model = param.split("-")[0]
        return check(
            f's.get_iam({{1}},"{model}").at(0)<1',
            1,
            'a.module_parameters={{"b",.05},{"n",1.526},{"K",4},{"L",.002},{"a_r",.16}};',
        )
    if key == "get_iam_interp":
        return (
            begin
            + ["a.theta_ref={0,80};a.iam_ref={1,.8};"]
            + [
                f'check_node("interp",s.get_iam({{{x}}},"interp").at(0),{y});'
                for x, y in [(0, 1), (40, 0.9), (80, 0.8)]
            ]
            + ["}"]
        )
    if key == "get_iam_schlick":
        return check('s.get_iam({0},"schlick").at(0)')
    if key == "get_iam_diffuse":
        return check(
            "std::isfinite(r.sky)&&std::isfinite(r.ground)",
            1,
            f'auto r=s.get_iam_diffuse({{30}},"{param}").at(0);',
        )
    if key == "get_iam_diffuse_marion":
        return check(
            "std::isfinite(r.sky)&&std::isfinite(r.ground)&&std::isfinite(r.horizon)",
            1,
            'auto r=s.get_iam_diffuse({30},"marion_diffuse","ashrae").at(0);',
        )
    invalid = {
        "get_iam_invalid": 's.get_iam({45},"bad")',
        "get_iam_diffuse_invalid": 's.get_iam_diffuse({45},"bad")',
        "get_iam_diffuse_marion_invalid": 's.get_iam_diffuse({45},"marion_diffuse","bad")',
        "get_iam_diffuse_marion_missing_model": 's.get_iam_diffuse({45},"marion_diffuse")',
        "get_ac_adr_multi": 'pair_system().get_ac("adr",{135,1232},{135,154})',
        "get_ac_invalid": 's.get_ac("bad",{50},{25})',
        "get_cell_temperature_invalid": 's.get_cell_temperature({1000},{25},{1},"bad")',
    }
    if key in invalid:
        return reject(invalid[key])
    if key == "multi_array_calcparams_value_error":
        args = "{1},{1,1}" if "-1-celltemp" in param else "{1,1},{1}"
        return reject("pair_system()." + param.split("-")[0] + "(" + args + ")")
    if key == "multiple_array_pvwatts_dc_value_error":
        return reject("pair_system().pvwatts_dc({10},{1,1})")
    if key == "pvwatts_losses":
        return check(
            "s.pvwatts_losses()", 14.934904081381827, 's.losses_parameters["age"]=1;'
        )
    if key == "dc_ohms_from_percent":
        return check(
            "s.dc_ohms_from_percent().at(0)",
            0.1425,
            'a.module_parameters={{"I_mp_ref",8},{"V_mp_ref",38}};a.array_losses_parameters["dc_ohmic_percent"]=3;',
        )
    if key in ("pvwatts_dc", "pvwatts_dc_kwargs"):
        extra = key.endswith("kwargs")
        setup = 'a.module_parameters={{"pdc0",100},{"gamma_pdc",-.003}};'
        if extra:
            setup += 'a.module_parameters.insert({{"temp_ref",20},{"k",.01},{"cap_adjustment",1}});'
        return check(
            "s.pvwatts_dc({900},{30}).at(0)", 87.175 if extra else 88.65, setup
        )
    if key in ("get_ac_pvwatts", "get_ac_pvwatts_kwargs"):
        extra = key.endswith("kwargs")
        setup = 's.inverter_parameters["pdc0"]=90;'
        if extra:
            setup += (
                's.inverter_parameters.insert({{"eta_inv_nom",.95},{"eta_inv_ref",1}});'
            )
        return check(
            's.get_ac("pvwatts",{50})', 45.89355 if extra else 48.12352391823181, setup
        )
    temp = {
        "sapm": ('{"a",-3.47},{"b",-.0594},{"deltaT",3}', 57.322504092500964),
        "faiman": ("", 56.4070351758794),
        "ross": ('{"k",.0208}', 45.8),
        "noct": ('{"noct",45},{"module_efficiency",.2}', 55.23079049198452),
        "faiman_rad": (
            '{"u0",25*.86},{"u1",6.84*.88},{"sky_view",1},{"emissivity",.88}',
            48.608743992751386,
        ),
    }
    if key == "pvsyst_celltemp":
        return check(
            's.get_cell_temperature({800},{45},{.5},"pvsyst").at(0)',
            82.62666666666667,
            'a.module_parameters={{"alpha_absorption",.85},{"module_efficiency",.17}};a.temperature_model_parameters={{"u_c",15},{"u_v",0}};',
        )
    if key == "noct_celltemp_error":
        begin.append('a.temperature_model_parameters["module_efficiency"]=.2;')
        return reject(
            's.get_cell_temperature({1000},{25},{1},"noct_sam")', "missing column"
        )
    if key.endswith("_celltemp") or key == "sapm_celltemp_kwargs":
        model = key.split("_celltemp")[0]
        if model in temp:
            values, expected = temp[model]
            arg = ",{},{50}" if model == "faiman_rad" else ""
            if model == "noct":
                model = "noct_sam"
            return check(
                f's.get_cell_temperature({{1000}},{{25}},{{1}},"{model}"{arg}).at(0)',
                expected,
                "a.temperature_model_parameters={" + values + "};",
            )
    return []


def marion(test, param):
    if not test.startswith("test_marion_integrate_"):
        return []
    expr = "pvlib::iam::marion_integrate([](double x){return pvlib::iam::ashrae(x);},"
    if test.endswith("invalid"):
        return [
            'check_rejection("region",[]{(void)' + expr + '0,"bad",' + str(n) + ");});"
            for n in (0, 180)
        ]
    if test.endswith("ground_flat"):
        return ['check_node("horizon",' + expr + '0,"horizon",1800),0);']
    region, n, _ = param.split("-", 2)
    values = {
        "sky": [0.9523611991069362, 0.9596085829811408, 0.9619811198105501],
        "horizon": [0, 0.8329070417832541, 0.8987287652347437],
        "ground": [0, 0.719823559106309, 0.8186360238536674],
    }[region]
    inputs = list(zip([0, 20, 30], values))
    if test.endswith("scalar"):
        inputs = inputs[1:2]
    return [
        f'check_node("marion",{expr}{x},"{region}",{n}),{y});'
        for x, y in inputs + [("missing", "missing")]
    ]
