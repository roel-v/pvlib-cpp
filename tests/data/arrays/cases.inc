{Array a(FixedMount(30,180));a.module_parameters={{"b",.04},{"a_r",.15},{"Vmpo",35},{"Impo",9}};
a.modules_per_string=12;a.strings=3;a.array_losses_parameters={{"dc_ohmic_percent",2}};
check("resistance", 0, a.dc_ohms_from_percent(), 0.3111111111111111);
check("aoi", 0, a.get_aoi(20,180), 9.999999999999975);
check("poa_global", 0, a.get_irradiance(20,180,700,600,100).poa_global, 798.6034879406153);
check("poa_direct", 0, a.get_irradiance(20,180,700,600,100).poa_direct, 689.3654271085456);
check("poa_diffuse", 0, a.get_irradiance(20,180,700,600,100).poa_diffuse, 109.23806083206968);
check("poa_sky_diffuse", 0, a.get_irradiance(20,180,700,600,100).poa_sky_diffuse, 99.18996611590258);
check("poa_ground_diffuse", 0, a.get_irradiance(20,180,700,600,100).poa_ground_diffuse, 10.048094716167096);
check("aoi", 1, a.get_aoi(70,90), 72.77060343704109);
check("poa_global", 1, a.get_irradiance(70,90,700,600,100).poa_global, 307.25783772030326);
check("poa_direct", 1, a.get_irradiance(70,90,700,600,100).poa_direct, 207.3386929082168);
check("poa_diffuse", 1, a.get_irradiance(70,90,700,600,100).poa_diffuse, 99.91914481208644);
check("poa_sky_diffuse", 1, a.get_irradiance(70,90,700,600,100).poa_sky_diffuse, 89.87105009591934);
check("poa_ground_diffuse", 1, a.get_irradiance(70,90,700,600,100).poa_ground_diffuse, 10.048094716167096);
check("aoi", 2, a.get_aoi(89,270), 89.13398558911261);
check("poa_global", 2, a.get_irradiance(89,270,700,600,100).poa_global, 110.49910394438757);
check("poa_direct", 2, a.get_irradiance(89,270,700,600,100).poa_direct, 10.57995913230103);
check("poa_diffuse", 2, a.get_irradiance(89,270,700,600,100).poa_diffuse, 99.91914481208654);
check("poa_sky_diffuse", 2, a.get_irradiance(89,270,700,600,100).poa_sky_diffuse, 89.87105009591944);
check("poa_ground_diffuse", 2, a.get_irradiance(89,270,700,600,100).poa_ground_diffuse, 10.048094716167096);
check("iam", 0, a.get_iam(70,"ashrae"), 0.9230478239934765);
check("iam", 1, a.get_iam(70,"martin_ruiz"), 0.8988734647438379);
check("iam", 2, a.get_iam(70,"physical"), 0.8597201902165214);
check("iam", 3, a.get_iam(70,"schlick"), 0.8766716299194354);
{auto d=a.get_iam_diffuse(30,"schlick_diffuse","");
check("sky", 0, d.sky, 0.9659865771325046);
check("ground", 0, d.ground, 0.762879045766466);
}
{auto d=a.get_iam_diffuse(30,"martin_ruiz_diffuse","");
check("sky", 1, d.sky, 0.9599687211085716);
check("ground", 1, d.ground, 0.8121777913446098);
}
{auto d=a.get_iam_diffuse(30,"marion_diffuse","ashrae");
check("sky", 2, d.sky, 0.9693840753162598);
check("horizon", 0, d.horizon, 0.9182579245159872);
check("ground", 2, d.ground, 0.8522435956819421);
}
check("cell", 0, a.get_cell_temperature(800,20,2,"pvsyst"), 42.3448275862069);
check("cell", 1, a.get_cell_temperature(800,20,2,"faiman"), 40.682523267838675);
check("cell", 2, a.get_cell_temperature(800,20,2,"faiman_rad"), 40.682523267838675);
}
{Array a(SingleAxisTrackerMount(0,180));a.module_parameters={{"b",.04},{"a_r",.15},{"Vmpo",35},{"Impo",9}};
a.modules_per_string=12;a.strings=3;a.array_losses_parameters={{"dc_ohmic_percent",2}};
check("resistance", 1, a.dc_ohms_from_percent(), 0.3111111111111111);
check("aoi", 3, a.get_aoi(20,180), 19.999999999999993);
check("poa_global", 3, a.get_irradiance(20,180,700,600,100).poa_global, 757.7848345501359);
check("poa_direct", 3, a.get_irradiance(20,180,700,600,100).poa_direct, 657.7848345501359);
check("poa_diffuse", 3, a.get_irradiance(20,180,700,600,100).poa_diffuse, 100.0);
check("poa_sky_diffuse", 3, a.get_irradiance(20,180,700,600,100).poa_sky_diffuse, 100.0);
check("poa_ground_diffuse", 3, a.get_irradiance(20,180,700,600,100).poa_ground_diffuse, 0.0);
check("aoi", 4, a.get_aoi(70,90), 8.537736462515939e-07);
check("poa_global", 4, a.get_irradiance(70,90,700,600,100).poa_global, 931.808386683879);
check("poa_direct", 4, a.get_irradiance(70,90,700,600,100).poa_direct, 699.9999999999999);
check("poa_diffuse", 4, a.get_irradiance(70,90,700,600,100).poa_diffuse, 231.80838668387918);
check("poa_sky_diffuse", 4, a.get_irradiance(70,90,700,600,100).poa_sky_diffuse, 182.45989743330435);
check("poa_ground_diffuse", 4, a.get_irradiance(70,90,700,600,100).poa_ground_diffuse, 49.348489250574836);
check("aoi", 5, a.get_aoi(89,270), 86.49799761458442);
check("poa_global", 5, a.get_irradiance(89,270,700,600,100).poa_global, 270.8241929666781);
check("poa_direct", 5, a.get_irradiance(89,270,700,600,100).poa_direct, 42.75839577134419);
check("poa_diffuse", 5, a.get_irradiance(89,270,700,600,100).poa_diffuse, 228.0657971953339);
check("poa_sky_diffuse", 5, a.get_irradiance(89,270,700,600,100).poa_sky_diffuse, 227.99429943672448);
check("poa_ground_diffuse", 5, a.get_irradiance(89,270,700,600,100).poa_ground_diffuse, 0.07149775860942065);
check("iam", 4, a.get_iam(70,"ashrae"), 0.9230478239934765);
check("iam", 5, a.get_iam(70,"martin_ruiz"), 0.8988734647438379);
check("iam", 6, a.get_iam(70,"physical"), 0.8597201902165214);
check("iam", 7, a.get_iam(70,"schlick"), 0.8766716299194354);
{auto d=a.get_iam_diffuse(30,"schlick_diffuse","");
check("sky", 3, d.sky, 0.9659865771325046);
check("ground", 3, d.ground, 0.762879045766466);
}
{auto d=a.get_iam_diffuse(30,"martin_ruiz_diffuse","");
check("sky", 4, d.sky, 0.9599687211085716);
check("ground", 4, d.ground, 0.8121777913446098);
}
{auto d=a.get_iam_diffuse(30,"marion_diffuse","ashrae");
check("sky", 5, d.sky, 0.9693840753162598);
check("horizon", 1, d.horizon, 0.9182579245159872);
check("ground", 5, d.ground, 0.8522435956819421);
}
check("cell", 3, a.get_cell_temperature(800,20,2,"pvsyst"), 42.3448275862069);
check("cell", 4, a.get_cell_temperature(800,20,2,"faiman"), 40.682523267838675);
check("cell", 5, a.get_cell_temperature(800,20,2,"faiman_rad"), 40.682523267838675);
}
