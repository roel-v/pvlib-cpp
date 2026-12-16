{ response="{\"estimated_actuals\": [{\"dni\": 836, \"ghi\": 561, \"azimuth\": 110, \"surface_pressure\": 960, \"period_end\": \"2023-09-18T05:00:00.0000000Z\", \"period\": \"PT30M\"}]}";auto tab=get_solcast_live(send,-33.856784,151.215297,"dummy",1,{});
require(last.url=="https://api.solcast.com.au/data/live/radiation_and_weather");
require(tab.columns==Strings{"dni", "ghi", "solar_azimuth", "pressure"});
require(tab.rows.size()==1);
require(tab.utc.at(0)==1695012300LL);
check("live", 0, tab.numeric(0,"dni"), 836);
check("live", 1, tab.numeric(0,"solar_azimuth"), 250);
check("live", 2, tab.numeric(0,"pressure"), 96000);
}
require(last.headers.at("Authorization")=="Bearer dummy");
{ response="{\"estimated_actuals\": [{\"dni\": 836, \"ghi\": 561, \"azimuth\": 110, \"surface_pressure\": 960, \"period_end\": \"2023-09-18T05:00:00.0000000Z\", \"period\": \"PT30M\"}]}";auto tab=get_solcast_live(send,-33.856784,151.215297,"dummy",0,{});
require(last.url=="https://api.solcast.com.au/data/live/radiation_and_weather");
require(tab.columns==Strings{"dni", "ghi", "azimuth", "surface_pressure", "period_end", "period"});
require(tab.rows.size()==1);
check("live", 3, tab.numeric(0,"ghi"), 561);
}
require(last.headers.at("Authorization")=="Bearer dummy");
{ response="{\"estimated_actuals\": [{\"dni\": 836, \"ghi\": 561, \"azimuth\": 110, \"surface_pressure\": 960, \"period_end\": \"2023-09-18T05:00:00.0000000Z\", \"period\": \"PT30M\"}]}";auto tab=get_solcast_forecast(send,-33.856784,151.215297,"dummy",1,{});
require(last.url=="https://api.solcast.com.au/data/forecast/radiation_and_weather");
require(tab.columns==Strings{"dni", "ghi", "solar_azimuth", "pressure"});
require(tab.rows.size()==1);
require(tab.utc.at(0)==1695012300LL);
check("forecast", 0, tab.numeric(0,"dni"), 836);
check("forecast", 1, tab.numeric(0,"solar_azimuth"), 250);
check("forecast", 2, tab.numeric(0,"pressure"), 96000);
}
require(last.headers.at("Authorization")=="Bearer dummy");
{ response="{\"estimated_actuals\": [{\"dni\": 836, \"ghi\": 561, \"azimuth\": 110, \"surface_pressure\": 960, \"period_end\": \"2023-09-18T05:00:00.0000000Z\", \"period\": \"PT30M\"}]}";auto tab=get_solcast_forecast(send,-33.856784,151.215297,"dummy",0,{});
require(last.url=="https://api.solcast.com.au/data/forecast/radiation_and_weather");
require(tab.columns==Strings{"dni", "ghi", "azimuth", "surface_pressure", "period_end", "period"});
require(tab.rows.size()==1);
check("forecast", 3, tab.numeric(0,"ghi"), 561);
}
require(last.headers.at("Authorization")=="Bearer dummy");
{ response="{\"estimated_actuals\": [{\"dni\": 836, \"ghi\": 561, \"azimuth\": 110, \"surface_pressure\": 960, \"period_end\": \"2023-09-18T05:00:00.0000000Z\", \"period\": \"PT30M\"}]}";auto tab=get_solcast_historic(send,-33.856784,151.215297,"dummy",1,{{"start","2023-09-17"}});
require(last.url=="https://api.solcast.com.au/data/historic/radiation_and_weather");
require(tab.columns==Strings{"dni", "ghi", "solar_azimuth", "pressure"});
require(tab.rows.size()==1);
require(tab.utc.at(0)==1695012300LL);
check("historic", 0, tab.numeric(0,"dni"), 836);
check("historic", 1, tab.numeric(0,"solar_azimuth"), 250);
check("historic", 2, tab.numeric(0,"pressure"), 96000);
}
require(last.headers.at("Authorization")=="Bearer dummy");
{ response="{\"estimated_actuals\": [{\"dni\": 836, \"ghi\": 561, \"azimuth\": 110, \"surface_pressure\": 960, \"period_end\": \"2023-09-18T05:00:00.0000000Z\", \"period\": \"PT30M\"}]}";auto tab=get_solcast_historic(send,-33.856784,151.215297,"dummy",0,{{"start","2023-09-17"}});
require(last.url=="https://api.solcast.com.au/data/historic/radiation_and_weather");
require(tab.columns==Strings{"dni", "ghi", "azimuth", "surface_pressure", "period_end", "period"});
require(tab.rows.size()==1);
check("historic", 3, tab.numeric(0,"ghi"), 561);
}
require(last.headers.at("Authorization")=="Bearer dummy");
{ response="{\"estimated_actuals\": [{\"dni\": 836, \"ghi\": 561, \"azimuth\": 110, \"surface_pressure\": 960, \"period_end\": \"2023-09-18T05:00:00.0000000Z\", \"period\": \"PT30M\"}]}";auto tab=get_solcast_tmy(send,-33.856784,151.215297,"dummy",1,{});
require(last.url=="https://api.solcast.com.au/data/tmy/radiation_and_weather");
require(tab.columns==Strings{"dni", "ghi", "solar_azimuth", "pressure"});
require(tab.rows.size()==1);
require(tab.utc.at(0)==1695012300LL);
check("tmy", 0, tab.numeric(0,"dni"), 836);
check("tmy", 1, tab.numeric(0,"solar_azimuth"), 250);
check("tmy", 2, tab.numeric(0,"pressure"), 96000);
}
require(last.headers.at("Authorization")=="Bearer dummy");
{ response="{\"estimated_actuals\": [{\"dni\": 836, \"ghi\": 561, \"azimuth\": 110, \"surface_pressure\": 960, \"period_end\": \"2023-09-18T05:00:00.0000000Z\", \"period\": \"PT30M\"}]}";auto tab=get_solcast_tmy(send,-33.856784,151.215297,"dummy",0,{});
require(last.url=="https://api.solcast.com.au/data/tmy/radiation_and_weather");
require(tab.columns==Strings{"dni", "ghi", "azimuth", "surface_pressure", "period_end", "period"});
require(tab.rows.size()==1);
check("tmy", 3, tab.numeric(0,"ghi"), 561);
}
require(last.headers.at("Authorization")=="Bearer dummy");
{ response="# Summarization (integration) period: 0 year 1 month 0 day 0 h 0 min 0 s\n# Observation period;GHI\n2020-02-01T00:00:00.0/2020-03-01T00:00:00.0;6960\n";auto tab=get_cams(send,55.7906,12.5251,"2020-01-01","2020-05-04","test@example.invalid","mcclear",80,"1M");
require(last.url=="https://api.soda-solardata.com/service/wps?DataInputs=latitude=55.7906;longitude=12.5251;altitude=80;date_begin=2020-01-01;date_end=2020-05-04;time_ref=UT;summarization=P01M;username=test%2540example.invalid;verbose=false");
require(tab.columns==Strings{"Observation period", "ghi"});
require(tab.rows.size()==1);
require(tab.utc.at(0)==1582934400LL);
check("cams", 0, tab.numeric(0,"ghi"), 10.0);
}
