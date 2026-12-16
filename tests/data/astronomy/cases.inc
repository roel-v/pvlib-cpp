{ double t=1412955000.0;
raw={0.42982202768325806, 2.028092622756958, 0.42921018600463867, 2.028092622756958, 0.9985297322273254, 41922.0586863358, 41921.539997344844, 41921.299259775915, 41921.058200184765, 41920.54085129332, 41920.29944601232};cursor=0;auto point=pyephem(engine,t,site);
check("apparent_elevation", 0, point.apparent_elevation, 24.62698812800592);
check("apparent_azimuth", 0, point.apparent_azimuth, 116.20114774559151);
check("elevation", 0, point.elevation, 24.59193218209083);
check("azimuth", 0, point.azimuth, 116.20114774559151);
check("apparent_zenith", 0, point.apparent_zenith, 65.37301187199408);
check("zenith", 0, point.zenith, 65.40806781790917);
check("distance", 0, pyephem_earthsun_distance(engine,t), 0.9985297322273254);
{auto e=sun_rise_set_transit_ephem(engine,t,site,"next");
check("spa_sunrise", 0, e.sunrise, 1413033870.499413);
check("spa_sunset", 0, e.sunset, 1412989055.770594);
check("spa_transit", 0, e.transit, 1412968256.044639);
}
{auto e=sun_rise_set_transit_ephem(engine,t,site,"previous");
check("spa_sunrise", 1, e.sunrise, 1412947428.495964);
check("spa_sunset", 1, e.sunset, 1412902729.551743);
check("spa_transit", 1, e.transit, 1412881872.135464);
}
}
{ double t=1718938800.0;
raw={-0.0936054214835167, 5.276212692260742, -0.09831911325454712, 5.276212692260742, 1.0162111520767212, 45463.012351187725, 45463.607068324425, 45463.30971406313, 45462.01219876757, 45462.606929791036, 45462.30956406443};cursor=0;auto point=pyephem(engine,t,site);
check("apparent_elevation", 1, point.apparent_elevation, -5.363195590548711);
check("apparent_azimuth", 1, point.apparent_azimuth, 302.30471907989795);
check("elevation", 1, point.elevation, -5.633270234954302);
check("azimuth", 1, point.azimuth, 302.30471907989795);
check("apparent_zenith", 1, point.apparent_zenith, 95.36319559054871);
check("zenith", 1, point.zenith, 95.6332702349543);
check("distance", 1, pyephem_earthsun_distance(engine,t), 1.0162111520767212);
{auto e=sun_rise_set_transit_ephem(engine,t,site,"next");
check("spa_sunrise", 2, e.sunrise, 1718972267.14262);
check("spa_sunset", 2, e.sunset, 1719023650.70323);
check("spa_transit", 2, e.transit, 1718997959.295054);
}
{auto e=sun_rise_set_transit_ephem(engine,t,site,"previous");
check("spa_sunrise", 3, e.sunrise, 1718885853.973518);
check("spa_sunset", 3, e.sunset, 1718937238.733946);
check("spa_transit", 3, e.transit, 1718911546.335167);
}
}
if(live && std::abs(calc_time(engine,1412946000.0,1412960400.0,site,"alt",0.4310963252425994)-1412955023.139273)>.002)return 1;
if(live && std::abs(calc_time(engine,1412946000.0,1412960400.0,site,"az",2.029817920069405)-1412955033.620977)>.002)return 1;
