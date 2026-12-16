const std::map<std::string,Layout> layouts{
{"0100",{{"day","minute","ghi","ghi_std","ghi_min","ghi_max","dni","dni_std","dni_min","dni_max","empty","empty","empty","empty","empty","dhi","dhi_std","dhi_min","dhi_max","lwd","lwd_std","lwd_min","lwd_max","temp_air","relative_humidity","pressure"},{{0,3},{4,9},{10,16},{16,22},{22,27},{27,32},{32,39},{39,45},{45,50},{50,55},{55,64},{64,70},{70,75}}}},
{"0300",{{"day","minute","gri","gri_std","gri_min","gri_max","lwu","lwu_std","lwu_min","lwu_max","net_radiation","net_radiation_std","net_radiation_min","net_radiation_max"},{{1,3},{4,9},{10,16},{16,22},{22,27},{27,31},{31,38},{38,44},{44,49},{49,54},{54,61},{61,67},{67,72},{72,78}}}},
{"0500",{{"day","minute","uva_global","uva_global_std","uva_global_min","uva_global_max","uvb_direct","uvb_direct_std","uvb_direct_min","uvb_direct_max","empty","empty","empty","empty","empty","empty","uvb_global","uvb_global_std","uvb_global_min","uvb_global_max","uvb_diffuse","uvb_diffuse_std","uvb_diffuse_min","uvb_diffuse_max","uvb_reflected","uvb_reflected_std","uvb_reflected_min","uvb_reflected_max"},{{0,3},{3,8},{8,14},{14,20},{20,26},{26,32},{32,38},{38,44},{44,50},{50,56},{56,62},{62,68},{68,74},{74,80}}}},
};
const Mapping cams_map{
    {"TOA","ghi_extra"},
    {"Clear sky GHI","ghi_clear"},
    {"Clear sky BHI","bhi_clear"},
    {"Clear sky DHI","dhi_clear"},
    {"Clear sky BNI","dni_clear"},
    {"GHI","ghi"},
    {"BHI","bhi"},
    {"DHI","dhi"},
    {"BNI","dni"},
    {"sza","solar_zenith"},
};
const Mapping period{
    {"0 year 0 month 0 day 0 h 1 min 0 s","1min"},
    {"0 year 0 month 0 day 0 h 15 min 0 s","15min"},
    {"0 year 0 month 0 day 1 h 0 min 0 s","1h"},
    {"0 year 0 month 1 day 0 h 0 min 0 s","1d"},
    {"0 year 1 month 0 day 0 h 0 min 0 s","1M"},
};
const Strings integrated_names{"TOA","Clear sky GHI","Clear sky BHI","Clear sky DHI","Clear sky BNI","GHI","BHI","DHI","BNI","GHI no corr","BHI no corr","DHI no corr","BNI no corr"};
