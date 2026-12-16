{ std::istringstream input("Time Zone,Local Time Zone,Latitude,Longitude,Elevation,City\n-7,-7,44,-111,800,\"Site, 1\"\nYear,Month,Day,Hour,Minute,GHI\n2020,2,29,17,45,300\n");
auto tab=read_nsrdb_psm4(input);
require(tab.columns==Strings{"Year", "Month", "Day", "Hour", "Minute", "ghi"});
require(tab.utc.size()==1 && tab.rows.size()==tab.utc.size());
require(std::abs(number(tab.meta.at("latitude"))-(44.0))<1e-8);
require(std::abs(number(tab.meta.at("longitude"))-(-111.0))<1e-8);
require(std::abs(number(tab.meta.at("altitude"))-(800))<1e-8);
require(tab.utc.at(0)==1583023500LL);
check("read_nsrdb_psm4",0,tab.numeric(0,"ghi"),300.0);
}
{ std::istringstream input("DATE (MM/DD/YYYY),PST,X\n03/01/2022,10:31,125\n");
auto tab=read_midc(input);
require(tab.columns==Strings{"DATE (MM/DD/YYYY)", "PST", "X"});
require(tab.utc.size()==1 && tab.rows.size()==tab.utc.size());
require(tab.utc.at(0)==1646159460LL);
check("read_midc",0,tab.numeric(0,"X"),125.0);
}
{ std::istringstream input("94255\t2018\t1000\t0\n1\t1\t2\t12\n1\t2\t3\t99\n");
auto tab=read_srml(input);
require(tab.columns==Strings{"ghi_0", "ghi_0_flag"});
require(tab.utc.size()==2 && tab.rows.size()==tab.utc.size());
require(tab.utc.at(0)==1514793600LL);
check("read_srml",0,tab.numeric(0,"ghi_0"),2.0);
require(tab.utc.at(1)==1514793660LL);
check("read_srml",1,tab.numeric(1,"ghi_0"),missing);
}
if(argc==2){ std::ifstream input(root/"tests/data/midc_20181014.txt");
auto tab=read_midc(input);
require(tab.columns==Strings{"DATE (MM/DD/YYYY)", "MST", "Global PSP [W/m^2]", "Global PSP (Accumulated) [kWhr/m^2]", "Temperature @ 2m [deg C]", "Temperature @ 50m [deg C]", "Temperature @ 80m [deg C]"});
require(tab.utc.size()==1440 && tab.rows.size()==tab.utc.size());
require(tab.utc.at(0)==1539500400LL);
check("read_midc",1,tab.numeric(0,"Global PSP [W/m^2]"),-7.69272);
require(tab.utc.at(720)==1539543600LL);
check("read_midc",2,tab.numeric(720,"Global PSP [W/m^2]"),490.183);
require(tab.utc.at(1439)==1539586740LL);
check("read_midc",3,tab.numeric(1439,"Global PSP [W/m^2]"),-7.18206);
}
if(argc==2){ std::ifstream input(root/"tests/data/midc_raw_20181018.txt");
auto tab=read_midc(input,{},true);
require(tab.columns==Strings{"Unnamed: 0", "Year", "DOY", "MST", "Direct Normal [W/m^2]", "Diffuse Horiz [W/m^2]", "Global Horiz (tracker) [W/m^2]", "Global Horiz (platform) [W/m^2]", "Temp CHP1 [deg C]", "Temp CM22 (tracker) [deg C]", "Temp CM22 (platform) [deg C]", "CR1000 Temp [deg C]", "CR1000 Battery [VDC]", "Air Temperature [deg C]", "Rel Humidity [%]", "Station Pressure [mBar]", "Avg Wind Speed @ 3m [m/s]", "Avg Wind Direction @ 3m [deg from N]", "Peak Wind Speed @ 3m [m/s]"});
require(tab.utc.size()==1440 && tab.rows.size()==tab.utc.size());
require(tab.utc.at(0)==1539846000LL);
check("read_midc",4,tab.numeric(0,"Direct Normal [W/m^2]"),-0.411739);
require(tab.utc.at(720)==1539889200LL);
check("read_midc",5,tab.numeric(720,"Direct Normal [W/m^2]"),1001.37);
require(tab.utc.at(1439)==1539932340LL);
check("read_midc",6,tab.numeric(1439,"Direct Normal [W/m^2]"),-0.43341);
}
if(argc==2){ std::ifstream input(root/"tests/data/SRML-day-EUPO1801.txt");
auto tab=read_srml(input);
require(tab.columns==Strings{"ghi_0", "ghi_0_flag", "dni_0", "dni_0_flag", "dni_1", "dni_1_flag", "7008", "7008_flag"});
require(tab.utc.size()==1440 && tab.rows.size()==tab.utc.size());
require(tab.utc.at(0)==1514793600LL);
check("read_srml",2,tab.numeric(0,"ghi_0"),0.0);
require(tab.utc.at(720)==1514836800LL);
check("read_srml",3,tab.numeric(720,"ghi_0"),90.0);
require(tab.utc.at(1439)==1514879940LL);
check("read_srml",4,tab.numeric(1439,"ghi_0"),0.0);
}
if(argc==2){ std::ifstream input(root/"tests/data/test_read_psm4.csv");
auto tab=read_nsrdb_psm4(input);
require(tab.columns==Strings{"Year", "Month", "Day", "Hour", "Minute", "temp_air", "Alpha", "aod", "Asymmetry", "dhi_clear", "dni_clear", "ghi_clear", "Cloud Fill Flag", "Cloud Type", "temp_dew", "dhi", "dni", "Fill Flag", "ghi", "Ozone", "relative_humidity", "solar_zenith", "SSA", "albedo", "pressure", "precipitable_water", "wind_direction", "wind_speed"});
require(tab.utc.size()==17520 && tab.rows.size()==tab.utc.size());
require(std::abs(number(tab.meta.at("latitude"))-(40.53))<1e-8);
require(std::abs(number(tab.meta.at("longitude"))-(-108.54))<1e-8);
require(std::abs(number(tab.meta.at("altitude"))-(2168))<1e-8);
require(tab.utc.at(0)==1672556400LL);
check("read_nsrdb_psm4",1,tab.numeric(0,"ghi"),0.0);
require(tab.utc.at(8760)==1688324400LL);
check("read_nsrdb_psm4",2,tab.numeric(8760,"ghi"),1029.0);
require(tab.utc.at(17519)==1704090600LL);
check("read_nsrdb_psm4",3,tab.numeric(17519,"ghi"),0.0);
}
if(argc==2){ std::ifstream input(root/"tests/data/Burlington, United States SolarAnywhere Typical GHI Year Lat_44_465 Lon_-73_205 SA format.csv");
auto tab=read_solaranywhere(input);
require(tab.columns==Strings{"ObservationTime(LST)", "ghi", "dni", "temp_air", "wind_speed", "relative_humidity", "Liquid Precipitation (kg/m2)", "Solid Precipitation (kg/m2)", "Snow Depth (m)", "ghi_clear", "dni_clear", "dhi_clear", "IrradianceObservationType", "LeadTime", "DataVersion", "ObservationTime(GMT)", "dhi", "AmbientTemperatureObservationType", "WindSpeedObservationType", "albedo", "Particulate Matter 10 (\u00b5g/m3)", "Particulate Matter 2.5 (\u00b5g/m3)"});
require(tab.utc.size()==72 && tab.rows.size()==tab.utc.size());
require(std::abs(number(tab.meta.at("latitude"))-(44.465))<1e-8);
require(std::abs(number(tab.meta.at("longitude"))-(-73.205))<1e-8);
require(std::abs(number(tab.meta.at("TZ"))-(-5.0))<1e-8);
require(std::abs(number(tab.meta.at("altitude"))-(41.0))<1e-8);
require(tab.utc.at(0)==946706400LL);
check("read_solaranywhere",0,tab.numeric(0,"ghi"),0.0);
require(tab.utc.at(36)==946836000LL);
check("read_solaranywhere",1,tab.numeric(36,"ghi"),108.0);
require(tab.utc.at(71)==946962000LL);
check("read_solaranywhere",2,tab.numeric(71,"ghi"),0.0);
}
