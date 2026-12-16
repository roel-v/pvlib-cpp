{ const auto& item=solcast::variable_map().at(0);
if(item.source!="air_temp"||item.pvlib_name!="temp_air")return 1;
check("solcast",0,item.conversion(-35.0),-35.0);
check("solcast",1,item.conversion(0.0),0.0);
check("solcast",2,item.conversion(180.0),180.0);
check("solcast",3,item.conversion(410.0),410.0);
}
{ const auto& item=solcast::variable_map().at(1);
if(item.source!="surface_pressure"||item.pvlib_name!="pressure")return 1;
check("solcast",4,item.conversion(-35.0),-3500.0);
check("solcast",5,item.conversion(0.0),0.0);
check("solcast",6,item.conversion(180.0),18000.0);
check("solcast",7,item.conversion(410.0),41000.0);
}
{ const auto& item=solcast::variable_map().at(2);
if(item.source!="dewpoint_temp"||item.pvlib_name!="temp_dew")return 1;
check("solcast",8,item.conversion(-35.0),-35.0);
check("solcast",9,item.conversion(0.0),0.0);
check("solcast",10,item.conversion(180.0),180.0);
check("solcast",11,item.conversion(410.0),410.0);
}
{ const auto& item=solcast::variable_map().at(3);
if(item.source!="gti"||item.pvlib_name!="poa_global")return 1;
check("solcast",12,item.conversion(-35.0),-35.0);
check("solcast",13,item.conversion(0.0),0.0);
check("solcast",14,item.conversion(180.0),180.0);
check("solcast",15,item.conversion(410.0),410.0);
}
{ const auto& item=solcast::variable_map().at(4);
if(item.source!="wind_speed_10m"||item.pvlib_name!="wind_speed")return 1;
check("solcast",16,item.conversion(-35.0),-35.0);
check("solcast",17,item.conversion(0.0),0.0);
check("solcast",18,item.conversion(180.0),180.0);
check("solcast",19,item.conversion(410.0),410.0);
}
{ const auto& item=solcast::variable_map().at(5);
if(item.source!="wind_direction_10m"||item.pvlib_name!="wind_direction")return 1;
check("solcast",20,item.conversion(-35.0),-35.0);
check("solcast",21,item.conversion(0.0),0.0);
check("solcast",22,item.conversion(180.0),180.0);
check("solcast",23,item.conversion(410.0),410.0);
}
{ const auto& item=solcast::variable_map().at(6);
if(item.source!="azimuth"||item.pvlib_name!="solar_azimuth")return 1;
check("solcast",24,item.conversion(-35.0),35.0);
check("solcast",25,item.conversion(0.0),0.0);
check("solcast",26,item.conversion(180.0),180.0);
check("solcast",27,item.conversion(410.0),310.0);
}
{ const auto& item=solcast::variable_map().at(7);
if(item.source!="precipitable_water"||item.pvlib_name!="precipitable_water")return 1;
check("solcast",28,item.conversion(-35.0),-3.5);
check("solcast",29,item.conversion(0.0),0.0);
check("solcast",30,item.conversion(180.0),18.0);
check("solcast",31,item.conversion(410.0),41.0);
}
{ const auto& item=solcast::variable_map().at(8);
if(item.source!="zenith"||item.pvlib_name!="solar_zenith")return 1;
check("solcast",32,item.conversion(-35.0),-35.0);
check("solcast",33,item.conversion(0.0),0.0);
check("solcast",34,item.conversion(180.0),180.0);
check("solcast",35,item.conversion(410.0),410.0);
}
{ const auto& item=solcast::variable_map().at(9);
if(item.source!="clearsky_dhi"||item.pvlib_name!="dhi_clear")return 1;
check("solcast",36,item.conversion(-35.0),-35.0);
check("solcast",37,item.conversion(0.0),0.0);
check("solcast",38,item.conversion(180.0),180.0);
check("solcast",39,item.conversion(410.0),410.0);
}
{ const auto& item=solcast::variable_map().at(10);
if(item.source!="clearsky_dni"||item.pvlib_name!="dni_clear")return 1;
check("solcast",40,item.conversion(-35.0),-35.0);
check("solcast",41,item.conversion(0.0),0.0);
check("solcast",42,item.conversion(180.0),180.0);
check("solcast",43,item.conversion(410.0),410.0);
}
{ const auto& item=solcast::variable_map().at(11);
if(item.source!="clearsky_ghi"||item.pvlib_name!="ghi_clear")return 1;
check("solcast",44,item.conversion(-35.0),-35.0);
check("solcast",45,item.conversion(0.0),0.0);
check("solcast",46,item.conversion(180.0),180.0);
check("solcast",47,item.conversion(410.0),410.0);
}
{ const auto& item=solcast::variable_map().at(12);
if(item.source!="clearsky_gti"||item.pvlib_name!="poa_global_clear")return 1;
check("solcast",48,item.conversion(-35.0),-35.0);
check("solcast",49,item.conversion(0.0),0.0);
check("solcast",50,item.conversion(180.0),180.0);
check("solcast",51,item.conversion(410.0),410.0);
}
{ const auto& item=solargis::variable_map().at(0);
if(item.source!="GHI"||item.pvlib_name!="ghi")return 1;
check("solargis",0,item.conversion(-35.0),-35.0);
check("solargis",1,item.conversion(0.0),0.0);
check("solargis",2,item.conversion(180.0),180.0);
check("solargis",3,item.conversion(410.0),410.0);
}
{ const auto& item=solargis::variable_map().at(1);
if(item.source!="GHI_C"||item.pvlib_name!="ghi_clear")return 1;
check("solargis",4,item.conversion(-35.0),-35.0);
check("solargis",5,item.conversion(0.0),0.0);
check("solargis",6,item.conversion(180.0),180.0);
check("solargis",7,item.conversion(410.0),410.0);
}
{ const auto& item=solargis::variable_map().at(2);
if(item.source!="GHIc"||item.pvlib_name!="ghi_clear")return 1;
check("solargis",8,item.conversion(-35.0),-35.0);
check("solargis",9,item.conversion(0.0),0.0);
check("solargis",10,item.conversion(180.0),180.0);
check("solargis",11,item.conversion(410.0),410.0);
}
{ const auto& item=solargis::variable_map().at(3);
if(item.source!="DNI"||item.pvlib_name!="dni")return 1;
check("solargis",12,item.conversion(-35.0),-35.0);
check("solargis",13,item.conversion(0.0),0.0);
check("solargis",14,item.conversion(180.0),180.0);
check("solargis",15,item.conversion(410.0),410.0);
}
{ const auto& item=solargis::variable_map().at(4);
if(item.source!="DNI_C"||item.pvlib_name!="dni_clear")return 1;
check("solargis",16,item.conversion(-35.0),-35.0);
check("solargis",17,item.conversion(0.0),0.0);
check("solargis",18,item.conversion(180.0),180.0);
check("solargis",19,item.conversion(410.0),410.0);
}
{ const auto& item=solargis::variable_map().at(5);
if(item.source!="DNIc"||item.pvlib_name!="dni_clear")return 1;
check("solargis",20,item.conversion(-35.0),-35.0);
check("solargis",21,item.conversion(0.0),0.0);
check("solargis",22,item.conversion(180.0),180.0);
check("solargis",23,item.conversion(410.0),410.0);
}
{ const auto& item=solargis::variable_map().at(6);
if(item.source!="DIF"||item.pvlib_name!="dhi")return 1;
check("solargis",24,item.conversion(-35.0),-35.0);
check("solargis",25,item.conversion(0.0),0.0);
check("solargis",26,item.conversion(180.0),180.0);
check("solargis",27,item.conversion(410.0),410.0);
}
{ const auto& item=solargis::variable_map().at(7);
if(item.source!="GTI"||item.pvlib_name!="poa_global")return 1;
check("solargis",28,item.conversion(-35.0),-35.0);
check("solargis",29,item.conversion(0.0),0.0);
check("solargis",30,item.conversion(180.0),180.0);
check("solargis",31,item.conversion(410.0),410.0);
}
{ const auto& item=solargis::variable_map().at(8);
if(item.source!="GTI_C"||item.pvlib_name!="poa_global_clear")return 1;
check("solargis",32,item.conversion(-35.0),-35.0);
check("solargis",33,item.conversion(0.0),0.0);
check("solargis",34,item.conversion(180.0),180.0);
check("solargis",35,item.conversion(410.0),410.0);
}
{ const auto& item=solargis::variable_map().at(9);
if(item.source!="GTIc"||item.pvlib_name!="poa_global_clear")return 1;
check("solargis",36,item.conversion(-35.0),-35.0);
check("solargis",37,item.conversion(0.0),0.0);
check("solargis",38,item.conversion(180.0),180.0);
check("solargis",39,item.conversion(410.0),410.0);
}
{ const auto& item=solargis::variable_map().at(10);
if(item.source!="SE"||item.pvlib_name!="solar_elevation")return 1;
check("solargis",40,item.conversion(-35.0),-35.0);
check("solargis",41,item.conversion(0.0),0.0);
check("solargis",42,item.conversion(180.0),180.0);
check("solargis",43,item.conversion(410.0),410.0);
}
{ const auto& item=solargis::variable_map().at(11);
if(item.source!="SA"||item.pvlib_name!="solar_azimuth")return 1;
check("solargis",44,item.conversion(-35.0),145.0);
check("solargis",45,item.conversion(0.0),180.0);
check("solargis",46,item.conversion(180.0),360.0);
check("solargis",47,item.conversion(410.0),590.0);
}
{ const auto& item=solargis::variable_map().at(12);
if(item.source!="TEMP"||item.pvlib_name!="temp_air")return 1;
check("solargis",48,item.conversion(-35.0),-35.0);
check("solargis",49,item.conversion(0.0),0.0);
check("solargis",50,item.conversion(180.0),180.0);
check("solargis",51,item.conversion(410.0),410.0);
}
{ const auto& item=solargis::variable_map().at(13);
if(item.source!="TD"||item.pvlib_name!="temp_dew")return 1;
check("solargis",52,item.conversion(-35.0),-35.0);
check("solargis",53,item.conversion(0.0),0.0);
check("solargis",54,item.conversion(180.0),180.0);
check("solargis",55,item.conversion(410.0),410.0);
}
{ const auto& item=solargis::variable_map().at(14);
if(item.source!="AP"||item.pvlib_name!="pressure")return 1;
check("solargis",56,item.conversion(-35.0),-3500.0);
check("solargis",57,item.conversion(0.0),0.0);
check("solargis",58,item.conversion(180.0),18000.0);
check("solargis",59,item.conversion(410.0),41000.0);
}
{ const auto& item=solargis::variable_map().at(15);
if(item.source!="RH"||item.pvlib_name!="relative_humidity")return 1;
check("solargis",60,item.conversion(-35.0),-35.0);
check("solargis",61,item.conversion(0.0),0.0);
check("solargis",62,item.conversion(180.0),180.0);
check("solargis",63,item.conversion(410.0),410.0);
}
{ const auto& item=solargis::variable_map().at(16);
if(item.source!="WS"||item.pvlib_name!="wind_speed")return 1;
check("solargis",64,item.conversion(-35.0),-35.0);
check("solargis",65,item.conversion(0.0),0.0);
check("solargis",66,item.conversion(180.0),180.0);
check("solargis",67,item.conversion(410.0),410.0);
}
{ const auto& item=solargis::variable_map().at(17);
if(item.source!="WD"||item.pvlib_name!="wind_direction")return 1;
check("solargis",68,item.conversion(-35.0),-35.0);
check("solargis",69,item.conversion(0.0),0.0);
check("solargis",70,item.conversion(180.0),180.0);
check("solargis",71,item.conversion(410.0),410.0);
}
{ const auto& item=solargis::variable_map().at(18);
if(item.source!="INC"||item.pvlib_name!="aoi")return 1;
check("solargis",72,item.conversion(-35.0),-35.0);
check("solargis",73,item.conversion(0.0),0.0);
check("solargis",74,item.conversion(180.0),180.0);
check("solargis",75,item.conversion(410.0),410.0);
}
{ const auto& item=solargis::variable_map().at(19);
if(item.source!="PWAT"||item.pvlib_name!="precipitable_water")return 1;
check("solargis",76,item.conversion(-35.0),-3.5);
check("solargis",77,item.conversion(0.0),0.0);
check("solargis",78,item.conversion(180.0),18.0);
check("solargis",79,item.conversion(410.0),41.0);
}
