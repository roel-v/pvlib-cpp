{ response="valid_time,latitude,longitude,t2m,ssrd,tp\n2020-06-01 15:00:00,40,-80,298.15,360000,0.01\n";auto tab=get_era5(era,40.01,-80.01,"2020-06-01","2020-06-01",{"temp_air","ghi","precipitation"},"dummy");
require(last.url=="https://example.invalid/data");
require(tab.columns==Strings{"temp_air", "ghi", "precipitation"});
require(tab.rows.size()==1);
require(tab.utc.at(0)==1591023600LL);
check("era5", 0, tab.numeric(0,"temp_air"), 25.0);
check("era5", 1, tab.numeric(0,"ghi"), 100.0);
check("era5", 2, tab.numeric(0,"precipitation"), 1.0);
}
other="lat,40\nlon,-80\nundef,-999\n\nTimestamp (UTC),Data\n2020-06-01 15:30:00,290\n2020-06-01 16:30:00,292\n";
{ response="lat,40\nlon,-80\nundef,-999\n\nTimestamp (UTC),Data\n2020-06-01 15:30:00,320\n2020-06-01 16:30:00,-999\n";auto tab=get_merra2(merra,40.01,-80.01,"2020-06-01T15:00:00","2020-06-01T17:00:00","dummy",{"M2T1NXRAD.5.12.4"},{"SWGDN","T2M"});
require(last.url=="https://api.giovanni.earthdata.nasa.gov/timeseries");
require(tab.columns==Strings{"ghi", "temp_air"});
require(tab.rows.size()==2);
require(tab.utc.at(0)==1591025400LL);
check("merra", 0, tab.numeric(0,"ghi"), 320.0);
check("merra", 1, tab.numeric(0,"temp_air"), 16.850000000000023);
require(tab.utc.at(1)==1591029000LL);
check("merra", 2, tab.numeric(1,"ghi"), missing);
check("merra", 3, tab.numeric(1,"temp_air"), 18.850000000000023);
}
