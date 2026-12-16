const Strings crn_names{"WBANNO", "UTC_DATE", "UTC_TIME", "LST_DATE", "LST_TIME", "CRX_VN", "LONGITUDE", "LATITUDE", "AIR_TEMPERATURE", "PRECIPITATION", "SOLAR_RADIATION", "SR_FLAG", "SURFACE_TEMPERATURE", "ST_TYPE", "ST_FLAG", "RELATIVE_HUMIDITY", "RH_FLAG", "SOIL_MOISTURE_5", "SOIL_TEMPERATURE_5", "WETNESS", "WET_FLAG", "WIND_1_5", "WIND_FLAG"};
const Widths crn_widths{6, 9, 5, 9, 5, 7, 8, 8, 8, 8, 7, 2, 8, 2, 2, 6, 2, 8, 8, 6, 2, 7, 1};
const Strings solrad_names{"year", "julian_day", "month", "day", "hour", "minute", "decimal_time", "solar_zenith", "ghi", "ghi_flag", "dni", "dni_flag", "dhi", "dhi_flag", "uvb", "uvb_flag", "uvb_temp", "uvb_temp_flag", "std_dw_psp", "std_direct", "std_diffuse", "std_uvb"};
const Widths solrad_widths{5, 4, 3, 3, 3, 3, 7, 7, 8, 2, 8, 2, 8, 2, 8, 2, 8, 2, 10, 10, 10, 9};
const Strings madison_names{"year", "julian_day", "month", "day", "hour", "minute", "decimal_time", "solar_zenith", "ghi", "ghi_flag", "dni", "dni_flag", "dhi", "dhi_flag", "uvb", "uvb_flag", "uvb_temp", "uvb_temp_flag", "dpir", "dpir_flag", "dpirc", "dpirc_flag", "dpird", "dpird_flag", "std_dw_psp", "std_direct", "std_diffuse", "std_uvb", "std_dpir", "std_dpirc", "std_dpird"};
const Widths madison_widths{5, 4, 3, 3, 3, 3, 7, 7, 8, 2, 8, 2, 8, 2, 8, 2, 8, 2, 8, 2, 8, 2, 8, 2, 10, 10, 10, 10, 10, 10, 9};
const Strings surfrad_names{"year", "jday", "month", "day", "hour", "minute", "dt", "zen", "dw_solar", "dw_solar_flag", "uw_solar", "uw_solar_flag", "direct_n", "direct_n_flag", "diffuse", "diffuse_flag", "dw_ir", "dw_ir_flag", "dw_casetemp", "dw_casetemp_flag", "dw_dometemp", "dw_dometemp_flag", "uw_ir", "uw_ir_flag", "uw_casetemp", "uw_casetemp_flag", "uw_dometemp", "uw_dometemp_flag", "uvb", "uvb_flag", "par", "par_flag", "netsolar", "netsolar_flag", "netir", "netir_flag", "totalnet", "totalnet_flag", "temp", "temp_flag", "rh", "rh_flag", "windspd", "windspd_flag", "winddir", "winddir_flag", "pressure", "pressure_flag"};
const Mapping crn_map{
    {"LONGITUDE","longitude"},
    {"LATITUDE","latitude"},
    {"AIR_TEMPERATURE","temp_air"},
    {"SOLAR_RADIATION","ghi"},
    {"SR_FLAG","ghi_flag"},
    {"RELATIVE_HUMIDITY","relative_humidity"},
    {"RH_FLAG","relative_humidity_flag"},
    {"WIND_1_5","wind_speed"},
    {"WIND_FLAG","wind_speed_flag"},
};
const Mapping surfrad_map{
    {"zen","solar_zenith"},
    {"dw_solar","ghi"},
    {"dw_solar_flag","ghi_flag"},
    {"direct_n","dni"},
    {"direct_n_flag","dni_flag"},
    {"diffuse","dhi"},
    {"diffuse_flag","dhi_flag"},
    {"temp","temp_air"},
    {"temp_flag","temp_air_flag"},
    {"windspd","wind_speed"},
    {"windspd_flag","wind_speed_flag"},
    {"winddir","wind_direction"},
    {"winddir_flag","wind_direction_flag"},
    {"rh","relative_humidity"},
    {"rh_flag","relative_humidity_flag"},
};
const std::map<std::string,double> sentinels{
    {"CRX_VN",-99999},
    {"AIR_TEMPERATURE",-9999},
    {"PRECIPITATION",-9999},
    {"SOLAR_RADIATION",-99999},
    {"SURFACE_TEMPERATURE",-9999},
    {"RELATIVE_HUMIDITY",-9999},
    {"SOIL_MOISTURE_5",-99},
    {"SOIL_TEMPERATURE_5",-9999},
    {"WETNESS",-9999},
    {"WIND_1_5",-99},
};
