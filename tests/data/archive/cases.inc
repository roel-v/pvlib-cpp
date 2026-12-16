{ recorded.clear();try{get_solrad(absent,"ABQ","2024-02-28","2024-03-01");return 1;}catch(const std::invalid_argument&){}
require(recorded.size()==3);
require(recorded.at(0).find("abq/2024/abq24059.dat")!=std::string::npos);
require(recorded.at(1).find("abq/2024/abq24060.dat")!=std::string::npos);
require(recorded.at(2).find("abq/2024/abq24061.dat")!=std::string::npos);
}
{ recorded.clear();try{get_surfrad(absent,"SLV","2024-02-28","2024-03-01");return 1;}catch(const std::invalid_argument&){}
require(recorded.size()==3);
require(recorded.at(0).find("slv/2024/slv24059.dat")!=std::string::npos);
require(recorded.at(1).find("slv/2024/slv24060.dat")!=std::string::npos);
require(recorded.at(2).find("slv/2024/slv24061.dat")!=std::string::npos);
}
{ recorded.clear();try{get_srml(absent,"EU","2024-02-28","2024-03-01");return 1;}catch(const std::invalid_argument&){}
require(recorded.size()==2);
require(recorded.at(0).find("EUPO2402.txt")!=std::string::npos);
require(recorded.at(1).find("EUPO2403.txt")!=std::string::npos);
}
{ response="{\"properties\": {\"parameter\": {\"ALLSKY_SFC_SW_DWN\": {\"2025020200\": 50.25, \"2025020201\": -999}, \"PS\": {\"2025020200\": 98, \"2025020201\": 101}, \"TQV\": {\"2025020200\": 10, \"2025020201\": 25}}}, \"header\": {\"fill_value\": -999}, \"parameters\": {}, \"times\": {}, \"geometry\": {\"coordinates\": [8, 45, 250]}}";auto tab=get_nasa_power(send,45,8,"2025-02-02","2025-02-02",{"ghi","pressure","precipitable_water"});
require(last.url=="https://power.larc.nasa.gov/api/temporal/hourly/point");
require(tab.columns==Strings{"ghi", "pressure", "precipitable_water"});
require(tab.rows.size()==2);
require(last.params.at("latitude")=="45");
require(last.params.at("longitude")=="8");
require(last.params.at("start")=="20250202");
require(last.params.at("end")=="20250202");
require(last.params.at("community")=="re");
require(last.params.at("parameters")=="ALLSKY_SFC_SW_DWN,PS,TQV");
require(last.params.at("format")=="json");
require(last.params.at("header")=="True");
require(last.params.at("time-standard")=="utc");
require(tab.utc.at(0)==1738454400LL);
check("nasa", 0, tab.numeric(0,"ghi"), 50.25);
check("nasa", 1, tab.numeric(0,"pressure"), 98000);
check("nasa", 2, tab.numeric(0,"precipitable_water"), 1.0);
require(tab.utc.at(1)==1738458000LL);
check("nasa", 3, tab.numeric(1,"ghi"), missing);
check("nasa", 4, tab.numeric(1,"pressure"), 101000);
check("nasa", 5, tab.numeric(1,"precipitable_water"), 2.5);
}
