{Array a;a.module_parameters={{"b",1.0},{"gamma_pdc",1.0},{"pdc0",1.0}};a.temperature_model_parameters={{"a",1.0},{"b",1.0},{"deltaT",1.0}};
PVSystem s({a,a},{{"pdc0",1.0}});ModelChain chain(s,site);
check("dc_model",0,chain.dc_model()=="pvwatts_dc",1);
check("ac_model",0,chain.ac_model()=="pvwatts_inverter",1);
check("aoi_model",0,chain.aoi_model()=="ashrae_aoi_loss",1);
check("temperature_model",0,chain.temperature_model()=="sapm_temp",1);
check("spectral_model",0,chain.spectral_model()=="no_spectral_loss",1);
round_trip(chain);
}
{Array a;a.module_parameters={{"Adjust",1.0},{"I_L_ref",1.0},{"I_o_ref",1.0},{"K",1.0},{"L",1.0},{"R_s",1.0},{"R_sh_ref",1.0},{"a_ref",1.0},{"alpha_sc",1.0},{"n",1.0}};a.temperature_model_parameters={{"u_c",1.0},{"u_v",1.0}};
PVSystem s({a,a},{{"C0",1.0},{"C1",1.0},{"C2",1.0},{"pdc0",1.0}});ModelChain chain(s,site);
check("dc_model",1,chain.dc_model()=="cec",1);
check("ac_model",1,chain.ac_model()=="sandia_inverter",1);
check("aoi_model",1,chain.aoi_model()=="physical_aoi_loss",1);
check("temperature_model",1,chain.temperature_model()=="pvsyst_temp",1);
check("spectral_model",1,chain.spectral_model()=="no_spectral_loss",1);
round_trip(chain);
}
{Array a;a.module_parameters={{"I_L_ref",1.0},{"I_o_ref",1.0},{"R_s",1.0},{"R_sh_ref",1.0},{"a_r",1.0},{"a_ref",1.0},{"alpha_sc",1.0}};a.temperature_model_parameters={{"u0",1.0},{"u1",1.0}};
PVSystem s({a,a},{{"pdc0",1.0}});ModelChain chain(s,site);
check("dc_model",2,chain.dc_model()=="desoto",1);
check("ac_model",2,chain.ac_model()=="pvwatts_inverter",1);
check("aoi_model",2,chain.aoi_model()=="martin_ruiz_aoi_loss",1);
check("temperature_model",2,chain.temperature_model()=="faiman_temp",1);
check("spectral_model",2,chain.spectral_model()=="no_spectral_loss",1);
round_trip(chain);
}
{Array a;a.module_parameters={{"EgRef",1.0},{"I_L_ref",1.0},{"I_o_ref",1.0},{"K",1.0},{"L",1.0},{"R_s",1.0},{"R_sh_0",1.0},{"R_sh_exp",1.0},{"R_sh_ref",1.0},{"alpha_sc",1.0},{"cells_in_series",1.0},{"gamma_ref",1.0},{"mu_gamma",1.0},{"n",1.0}};a.temperature_model_parameters={{"noct_installed",1.0}};
PVSystem s({a,a},{{"pdc0",1.0}});ModelChain chain(s,site);
check("dc_model",3,chain.dc_model()=="pvsyst",1);
check("ac_model",3,chain.ac_model()=="pvwatts_inverter",1);
check("aoi_model",3,chain.aoi_model()=="physical_aoi_loss",1);
check("temperature_model",3,chain.temperature_model()=="fuentes_temp",1);
check("spectral_model",3,chain.spectral_model()=="no_spectral_loss",1);
round_trip(chain);
}
{Array a;a.module_parameters={{"A0",1.0},{"A1",1.0},{"Aimp",1.0},{"Aisc",1.0},{"B0",1.0},{"B1",1.0},{"B2",1.0},{"B3",1.0},{"B4",1.0},{"B5",1.0},{"Bvmpo",1.0},{"Bvoco",1.0},{"C0",1.0},{"C1",1.0},{"C2",1.0},{"C3",1.0},{"Cells_in_Series",1.0},{"Impo",1.0},{"Isco",1.0},{"Mbvmp",1.0},{"Mbvoc",1.0},{"N",1.0},{"Vmpo",1.0},{"Voco",1.0},{"b",1.0}};a.temperature_model_parameters={{"noct",1.0},{"module_efficiency",1.0}};
PVSystem s({a,a},{{"C0",1.0},{"C1",1.0},{"C2",1.0},{"pdc0",1.0}});ModelChain chain(s,site);
check("dc_model",4,chain.dc_model()=="sapm",1);
check("ac_model",4,chain.ac_model()=="sandia_inverter",1);
check("aoi_model",4,chain.aoi_model()=="sapm_aoi_loss",1);
check("temperature_model",4,chain.temperature_model()=="noct_sam_temp",1);
check("spectral_model",4,chain.spectral_model()=="no_spectral_loss",1);
round_trip(chain);
}
