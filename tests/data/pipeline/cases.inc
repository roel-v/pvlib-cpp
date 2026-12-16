{std::vector<Array> arrays;
{ Array a(FixedMount(30,90));a.module_parameters={{"pdc0",320},{"gamma_pdc",-0.004}};
a.temperature_model_parameters={{"a",-3.47},{"b",-0.0594},{"deltaT",3}};a.modules_per_string=10;
a.array_losses_parameters={{"dc_ohmic_percent",2}};arrays.push_back(a);}
{ Array a(FixedMount(30,270));a.module_parameters={{"pdc0",320},{"gamma_pdc",-0.004}};
a.temperature_model_parameters={{"a",-3.47},{"b",-0.0594},{"deltaT",3}};a.modules_per_string=10;
a.array_losses_parameters={{"dc_ohmic_percent",2}};arrays.push_back(a);}
PVSystem s(arrays,{{"pdc0",5000}});
auto chain=ModelChain::with_pvwatts(s,site);
{Input data;
data.push_back({1718982000.0,{{{"ghi",500},{"dni",600},{"dhi",100}}}});
data.push_back({1718996400.0,{{{"ghi",900},{"dni",800},{"dhi",120}}}});
data.push_back({1719010800.0,{{{"ghi",400},{"dni",550},{"dhi",90}}}});
data.push_back({1719025200.0,{{{"ghi",0},{"dni",0},{"dhi",0}}}});
chain.run_model(data);
{auto& r=chain.results.at(0);
check("ac", 0, r.ac, 1838.5939846358133);
check("effective_irradiance", 0, r.effective_irradiance.at(0), 674.6288197264619);
check("cell_temperature", 0, r.cell_temperature.at(0), 43.050688815672025);
check("dc", 0, r.dc.at(0).p_mp, 1721.012989753335);
check("effective_irradiance", 1, r.effective_irradiance.at(1), 69.68960560261227);
check("cell_temperature", 1, r.cell_temperature.at(1), 22.906472156602614);
check("dc", 1, r.dc.at(1).p_mp, 193.22168883891493);
}
{auto& r=chain.results.at(1);
check("ac", 1, r.ac, 3877.6266362969445);
check("effective_irradiance", 2, r.effective_irradiance.at(0), 852.790827797332);
check("cell_temperature", 2, r.cell_temperature.at(0), 49.122291450648014);
check("dc", 2, r.dc.at(0).p_mp, 2118.56632625008);
check("effective_irradiance", 3, r.effective_irradiance.at(1), 759.8139230683531);
check("cell_temperature", 3, r.cell_temperature.at(1), 46.029404582846524);
check("dc", 3, r.dc.at(1).p_mp, 1913.4324372703054);
}
{auto& r=chain.results.at(2);
check("ac", 2, r.ac, 2006.2236112494536);
check("effective_irradiance", 4, r.effective_irradiance.at(0), 153.11223766468666);
check("cell_temperature", 4, r.cell_temperature.at(0), 26.39213432797694);
check("dc", 4, r.dc.at(0).p_mp, 418.64984982760836);
check("effective_irradiance", 5, r.effective_irradiance.at(1), 651.7991367952599);
check("cell_temperature", 5, r.cell_temperature.at(1), 42.243563133713096);
check("dc", 5, r.dc.at(1).p_mp, 1668.5593243877086);
}
{auto& r=chain.results.at(3);
check("ac", 3, r.ac, 0.0);
check("effective_irradiance", 6, r.effective_irradiance.at(0), 0.0);
check("cell_temperature", 6, r.cell_temperature.at(0), 20.0);
check("dc", 6, r.dc.at(0).p_mp, 0.0);
check("effective_irradiance", 7, r.effective_irradiance.at(1), 0.0);
check("cell_temperature", 7, r.cell_temperature.at(1), 20.0);
check("dc", 7, r.dc.at(1).p_mp, 0.0);
}
}
{Input data;
data.push_back({1718982000.0,{{{"poa_global",500},{"poa_direct",400},{"poa_diffuse",100},{"module_temperature",28}},{{"poa_global",500},{"poa_direct",400},{"poa_diffuse",100},{"module_temperature",28}}}});
data.push_back({1718996400.0,{{{"poa_global",900},{"poa_direct",780},{"poa_diffuse",120},{"module_temperature",49}},{{"poa_global",900},{"poa_direct",780},{"poa_diffuse",120},{"module_temperature",49}}}});
data.push_back({1719010800.0,{{{"poa_global",400},{"poa_direct",310},{"poa_diffuse",90},{"module_temperature",32}},{{"poa_global",400},{"poa_direct",310},{"poa_diffuse",90},{"module_temperature",32}}}});
data.push_back({1719025200.0,{{{"poa_global",0},{"poa_direct",0},{"poa_diffuse",0},{"module_temperature",20}},{{"poa_global",0},{"poa_direct",0},{"poa_diffuse",0},{"module_temperature",20}}}});
chain.run_model_from_poa(data);
{auto& r=chain.results.at(0);
check("ac", 4, r.ac, 1728.5543817568243);
check("effective_irradiance", 8, r.effective_irradiance.at(0), 499.23029444513185);
check("cell_temperature", 8, r.cell_temperature.at(0), 29.5);
check("dc", 8, r.dc.at(0).p_mp, 1347.9649477356265);
check("effective_irradiance", 9, r.effective_irradiance.at(1), 167.70934431257328);
check("cell_temperature", 9, r.cell_temperature.at(1), 29.5);
check("dc", 9, r.dc.at(1).p_mp, 452.82972619346907);
}
{auto& r=chain.results.at(1);
check("ac", 5, r.ac, 4237.720670161527);
check("effective_irradiance", 10, r.effective_irradiance.at(0), 899.1274028011571);
check("cell_temperature", 10, r.cell_temperature.at(0), 51.7);
check("dc", 10, r.dc.at(0).p_mp, 2208.1884200895583);
check("effective_irradiance", 11, r.effective_irradiance.at(1), 896.1852285682863);
check("cell_temperature", 11, r.cell_temperature.at(1), 51.7);
check("dc", 11, r.dc.at(1).p_mp, 2200.9626642615517);
}
{auto& r=chain.results.at(2);
check("ac", 6, r.ac, 1813.491856023752);
check("effective_irradiance", 12, r.effective_irradiance.at(0), 310.17392004766265);
check("cell_temperature", 12, r.cell_temperature.at(0), 33.2);
check("dc", 12, r.dc.at(0).p_mp, 824.8742498446908);
check("effective_irradiance", 13, r.effective_irradiance.at(1), 399.89395858465195);
check("cell_temperature", 13, r.cell_temperature.at(1), 33.2);
check("dc", 13, r.dc.at(1).p_mp, 1063.4750628107306);
}
{auto& r=chain.results.at(3);
check("ac", 7, r.ac, 0.0);
check("effective_irradiance", 14, r.effective_irradiance.at(0), 0.0);
check("cell_temperature", 14, r.cell_temperature.at(0), 20.0);
check("dc", 14, r.dc.at(0).p_mp, 0.0);
check("effective_irradiance", 15, r.effective_irradiance.at(1), 0.0);
check("cell_temperature", 15, r.cell_temperature.at(1), 20.0);
check("dc", 15, r.dc.at(1).p_mp, 0.0);
}
}
{Input data;
data.push_back({1718982000.0,{{{"effective_irradiance",550},{"cell_temperature",25}},{{"effective_irradiance",550},{"cell_temperature",25}}}});
data.push_back({1718996400.0,{{{"effective_irradiance",880},{"cell_temperature",44}},{{"effective_irradiance",880},{"cell_temperature",44}}}});
data.push_back({1719010800.0,{{{"effective_irradiance",380},{"cell_temperature",35}},{{"effective_irradiance",380},{"cell_temperature",35}}}});
data.push_back({1719025200.0,{{{"effective_irradiance",0},{"cell_temperature",20}},{{"effective_irradiance",0},{"cell_temperature",20}}}});
chain.run_model_from_effective_irradiance(data);
{auto& r=chain.results.at(0);
check("ac", 8, r.ac, 2911.2290152351957);
check("effective_irradiance", 16, r.effective_irradiance.at(0), 550);
check("cell_temperature", 16, r.cell_temperature.at(0), 25);
check("dc", 16, r.dc.at(0).p_mp, 1512.2683718865453);
check("effective_irradiance", 17, r.effective_irradiance.at(1), 550);
check("cell_temperature", 17, r.cell_temperature.at(1), 25);
check("dc", 17, r.dc.at(1).p_mp, 1512.2683718865453);
}
{auto& r=chain.results.at(1);
check("ac", 9, r.ac, 4297.1374405326105);
check("effective_irradiance", 18, r.effective_irradiance.at(0), 880);
check("cell_temperature", 18, r.cell_temperature.at(0), 44);
check("dc", 18, r.dc.at(0).p_mp, 2235.737560997069);
check("effective_irradiance", 19, r.effective_irradiance.at(1), 880);
check("cell_temperature", 19, r.cell_temperature.at(1), 44);
check("dc", 19, r.dc.at(1).p_mp, 2235.737560997069);
}
{auto& r=chain.results.at(2);
check("ac", 10, r.ac, 1927.63769886459);
check("effective_irradiance", 20, r.effective_irradiance.at(0), 380);
check("cell_temperature", 20, r.cell_temperature.at(0), 35);
check("dc", 20, r.dc.at(0).p_mp, 1003.0463673894758);
check("effective_irradiance", 21, r.effective_irradiance.at(1), 380);
check("cell_temperature", 21, r.cell_temperature.at(1), 35);
check("dc", 21, r.dc.at(1).p_mp, 1003.0463673894758);
}
{auto& r=chain.results.at(3);
check("ac", 11, r.ac, 0.0);
check("effective_irradiance", 22, r.effective_irradiance.at(0), 0);
check("cell_temperature", 22, r.cell_temperature.at(0), 20);
check("dc", 22, r.dc.at(0).p_mp, 0.0);
check("effective_irradiance", 23, r.effective_irradiance.at(1), 0);
check("cell_temperature", 23, r.cell_temperature.at(1), 20);
check("dc", 23, r.dc.at(1).p_mp, 0.0);
}
}
}
{std::vector<Array> arrays;
{ Array a(FixedMount(30,180));a.module_parameters={{"Cells_in_Series",96},{"Isco",5.09115},{"Impo",4.54629},{"Voco",59.2608},{"Vmpo",48.3156},{"Aisc",0.000397},{"Aimp",0.000181},{"Bvoco",-0.21696},{"Mbvoc",0.0},{"Bvmpo",-0.235488},{"Mbvmp",0.0},{"N",1.4032},{"IXO",4.97599},{"IXXO",3.18803},{"FD",1},{"A0",0.928385},{"A1",0.068093},{"A2",-0.0157738},{"A3",0.0016606},{"A4",-6.93e-05},{"B0",1},{"B1",-0.002438},{"B2",0.0003103},{"B3",-1.246e-05},{"B4",2.11e-07},{"B5",-1.36e-09},{"C0",1.01284},{"C1",-0.0128398},{"C2",0.279317},{"C3",-7.24463},{"C4",0.996446},{"C5",0.003554},{"C6",1.15535},{"C7",-0.155353}};
a.temperature_model_parameters={{"a",-3.47},{"b",-0.0594},{"deltaT",3}};a.modules_per_string=1;
a.array_losses_parameters={{"dc_ohmic_percent",2}};arrays.push_back(a);}
PVSystem s(arrays,{{"Paco",250.0},{"Pdco",259.5220505},{"Vdco",40.24260317},{"Pso",1.771614224},{"C0",-2.48e-05},{"C1",-9.01e-05},{"C2",0.000669},{"C3",-0.0189},{"Pnt",0.02}});
auto chain=ModelChain::with_sapm(s,site);
{Input data;
data.push_back({1718982000.0,{{{"ghi",500},{"dni",600},{"dhi",100}}}});
data.push_back({1718996400.0,{{{"ghi",900},{"dni",800},{"dhi",120}}}});
data.push_back({1719010800.0,{{{"ghi",400},{"dni",550},{"dhi",90}}}});
data.push_back({1719025200.0,{{{"ghi",0},{"dni",0},{"dhi",0}}}});
chain.run_model(data);
{auto& r=chain.results.at(0);
check("ac", 12, r.ac, 57.3298261667986);
check("effective_irradiance", 24, r.effective_irradiance.at(0), 297.52732140984153);
check("cell_temperature", 24, r.cell_temperature.at(0), 30.931286057395244);
check("dc", 24, r.dc.at(0).p_mp, 60.584810782212514);
}
{auto& r=chain.results.at(1);
check("ac", 13, r.ac, 159.1842776904891);
check("effective_irradiance", 25, r.effective_irradiance.at(0), 854.4380489887753);
check("cell_temperature", 25, r.cell_temperature.at(0), 49.59637894215892);
check("dc", 25, r.dc.at(0).p_mp, 165.48285180425682);
}
{auto& r=chain.results.at(2);
check("ac", 14, r.ac, 74.92135502048657);
check("effective_irradiance", 26, r.effective_irradiance.at(0), 385.1516088614508);
check("cell_temperature", 26, r.cell_temperature.at(0), 33.461834225152565);
check("dc", 26, r.dc.at(0).p_mp, 78.66273703225586);
}
{auto& r=chain.results.at(3);
check("ac", 15, r.ac, -0.02);
check("effective_irradiance", 27, r.effective_irradiance.at(0), 0.0);
check("cell_temperature", 27, r.cell_temperature.at(0), 20.0);
check("dc", 27, r.dc.at(0).p_mp, 0.0);
}
}
{Input data;
data.push_back({1718982000.0,{{{"poa_global",500},{"poa_direct",400},{"poa_diffuse",100},{"module_temperature",28}}}});
data.push_back({1718996400.0,{{{"poa_global",900},{"poa_direct",780},{"poa_diffuse",120},{"module_temperature",49}}}});
data.push_back({1719010800.0,{{{"poa_global",400},{"poa_direct",310},{"poa_diffuse",90},{"module_temperature",32}}}});
data.push_back({1719025200.0,{{{"poa_global",0},{"poa_direct",0},{"poa_diffuse",0},{"module_temperature",20}}}});
chain.run_model_from_poa(data);
{auto& r=chain.results.at(0);
check("ac", 16, r.ac, 92.42705762703328);
check("effective_irradiance", 28, r.effective_irradiance.at(0), 459.3844456935846);
check("cell_temperature", 28, r.cell_temperature.at(0), 29.5);
check("dc", 28, r.dc.at(0).p_mp, 96.66698732113305);
}
{auto& r=chain.results.at(1);
check("ac", 17, r.ac, 163.43914368209187);
check("effective_irradiance", 29, r.effective_irradiance.at(0), 886.5311245966606);
check("cell_temperature", 29, r.cell_temperature.at(0), 51.7);
check("dc", 29, r.dc.at(0).p_mp, 169.8800905304138);
}
{auto& r=chain.results.at(2);
check("ac", 18, r.ac, 76.15238795632598);
check("effective_irradiance", 30, r.effective_irradiance.at(0), 390.49411213305575);
check("cell_temperature", 30, r.cell_temperature.at(0), 33.2);
check("dc", 30, r.dc.at(0).p_mp, 79.92842377894152);
}
{auto& r=chain.results.at(3);
check("ac", 19, r.ac, -0.02);
check("effective_irradiance", 31, r.effective_irradiance.at(0), 0.0);
check("cell_temperature", 31, r.cell_temperature.at(0), 20.0);
check("dc", 31, r.dc.at(0).p_mp, 0.0);
}
}
{Input data;
data.push_back({1718982000.0,{{{"effective_irradiance",550},{"cell_temperature",25}}}});
data.push_back({1718996400.0,{{{"effective_irradiance",880},{"cell_temperature",44}}}});
data.push_back({1719010800.0,{{{"effective_irradiance",380},{"cell_temperature",35}}}});
data.push_back({1719025200.0,{{{"effective_irradiance",0},{"cell_temperature",20}}}});
chain.run_model_from_effective_irradiance(data);
{auto& r=chain.results.at(0);
check("ac", 20, r.ac, 114.36188819475414);
check("effective_irradiance", 32, r.effective_irradiance.at(0), 550);
check("cell_temperature", 32, r.cell_temperature.at(0), 25);
check("dc", 32, r.dc.at(0).p_mp, 119.24329786161458);
}
{auto& r=chain.results.at(1);
check("ac", 21, r.ac, 169.0645956478013);
check("effective_irradiance", 33, r.effective_irradiance.at(0), 880);
check("cell_temperature", 33, r.cell_temperature.at(0), 44);
check("dc", 33, r.dc.at(0).p_mp, 175.67621616917987);
}
{auto& r=chain.results.at(2);
check("ac", 22, r.ac, 73.22128637475905);
check("effective_irradiance", 34, r.effective_irradiance.at(0), 380);
check("cell_temperature", 34, r.cell_temperature.at(0), 35);
check("dc", 34, r.dc.at(0).p_mp, 76.91472755989099);
}
{auto& r=chain.results.at(3);
check("ac", 23, r.ac, -0.02);
check("effective_irradiance", 35, r.effective_irradiance.at(0), 0);
check("cell_temperature", 35, r.cell_temperature.at(0), 20);
check("dc", 35, r.dc.at(0).p_mp, 0.0);
}
}
}
{std::vector<Array> arrays;
{ Array a(FixedMount(30,180));a.module_parameters={{"alpha_sc",0.002},{"I_L_ref",9},{"I_o_ref",1e-10},{"R_sh_ref",200},{"R_s",0.5},{"a_ref",1.5},{"Adjust",2},{"V_mp_ref",35},{"I_mp_ref",9},{"b",0.05}};
a.temperature_model_parameters={{"a",-3.47},{"b",-0.0594},{"deltaT",3}};a.modules_per_string=1;
a.array_losses_parameters={{"dc_ohmic_percent",2}};arrays.push_back(a);}
PVSystem s(arrays,{{"Paco",250.0},{"Pdco",259.5220505},{"Vdco",40.24260317},{"Pso",1.771614224},{"C0",-2.48e-05},{"C1",-9.01e-05},{"C2",0.000669},{"C3",-0.0189},{"Pnt",0.02}});
Models opt;opt.dc_ohmic="dc_ohms_from_percent";ModelChain chain(s,site,opt);
{Input data;
data.push_back({1718982000.0,{{{"ghi",500},{"dni",600},{"dhi",100}}}});
data.push_back({1718996400.0,{{{"ghi",900},{"dni",800},{"dhi",120}}}});
data.push_back({1719010800.0,{{{"ghi",400},{"dni",550},{"dhi",90}}}});
data.push_back({1719025200.0,{{{"ghi",0},{"dni",0},{"dhi",0}}}});
chain.run_model(data);
{auto& r=chain.results.at(0);
check("ac", 24, r.ac, 70.5169456387896);
check("effective_irradiance", 36, r.effective_irradiance.at(0), 301.80603114796924);
check("cell_temperature", 36, r.cell_temperature.at(0), 30.931286057395244);
check("dc", 36, r.dc.at(0).p_mp, 74.1226723023939);
}
{auto& r=chain.results.at(1);
check("ac", 25, r.ac, 179.10540516685055);
check("effective_irradiance", 37, r.effective_irradiance.at(0), 864.4930810142225);
check("cell_temperature", 37, r.cell_temperature.at(0), 49.59637894215892);
check("dc", 37, r.dc.at(0).p_mp, 186.2175317419314);
}
{auto& r=chain.results.at(2);
check("ac", 26, r.ac, 88.57934680374363);
check("effective_irradiance", 38, r.effective_irradiance.at(0), 382.46572797335784);
check("cell_temperature", 38, r.cell_temperature.at(0), 33.461834225152565);
check("dc", 38, r.dc.at(0).p_mp, 92.71000972516637);
}
{auto& r=chain.results.at(3);
check("ac", 27, r.ac, -0.02);
check("effective_irradiance", 39, r.effective_irradiance.at(0), 0.0);
check("cell_temperature", 39, r.cell_temperature.at(0), 20.0);
check("dc", 39, r.dc.at(0).p_mp, -0.0);
}
}
{Input data;
data.push_back({1718982000.0,{{{"poa_global",500},{"poa_direct",400},{"poa_diffuse",100},{"module_temperature",28}}}});
data.push_back({1718996400.0,{{{"poa_global",900},{"poa_direct",780},{"poa_diffuse",120},{"module_temperature",49}}}});
data.push_back({1719010800.0,{{{"poa_global",400},{"poa_direct",310},{"poa_diffuse",90},{"module_temperature",32}}}});
data.push_back({1719025200.0,{{{"poa_global",0},{"poa_direct",0},{"poa_diffuse",0},{"module_temperature",20}}}});
chain.run_model_from_poa(data);
{auto& r=chain.results.at(0);
check("ac", 28, r.ac, 110.19020464699244);
check("effective_irradiance", 40, r.effective_irradiance.at(0), 467.3706309495407);
check("cell_temperature", 40, r.cell_temperature.at(0), 29.5);
check("dc", 40, r.dc.at(0).p_mp, 114.97655186737653);
}
{auto& r=chain.results.at(1);
check("ac", 29, r.ac, 183.12179885963428);
check("effective_irradiance", 41, r.effective_irradiance.at(0), 896.8348015704811);
check("cell_temperature", 41, r.cell_temperature.at(0), 51.7);
check("dc", 41, r.dc.at(0).p_mp, 190.38267529518066);
}
{auto& r=chain.results.at(2);
check("ac", 30, r.ac, 89.93257918975456);
check("effective_irradiance", 42, r.effective_irradiance.at(0), 387.7991168517798);
check("cell_temperature", 42, r.cell_temperature.at(0), 33.2);
check("dc", 42, r.dc.at(0).p_mp, 94.10344458152777);
}
{auto& r=chain.results.at(3);
check("ac", 31, r.ac, -0.02);
check("effective_irradiance", 43, r.effective_irradiance.at(0), 0.0);
check("cell_temperature", 43, r.cell_temperature.at(0), 20.0);
check("dc", 43, r.dc.at(0).p_mp, -0.0);
}
}
{Input data;
data.push_back({1718982000.0,{{{"effective_irradiance",550},{"cell_temperature",25}}}});
data.push_back({1718996400.0,{{{"effective_irradiance",880},{"cell_temperature",44}}}});
data.push_back({1719010800.0,{{{"effective_irradiance",380},{"cell_temperature",35}}}});
data.push_back({1719025200.0,{{{"effective_irradiance",0},{"cell_temperature",20}}}});
chain.run_model_from_effective_irradiance(data);
{auto& r=chain.results.at(0);
check("ac", 32, r.ac, 131.9024472922486);
check("effective_irradiance", 44, r.effective_irradiance.at(0), 550);
check("cell_temperature", 44, r.cell_temperature.at(0), 25);
check("dc", 44, r.dc.at(0).p_mp, 137.37643786335872);
}
{auto& r=chain.results.at(1);
check("ac", 33, r.ac, 187.27530939838536);
check("effective_irradiance", 45, r.effective_irradiance.at(0), 880);
check("cell_temperature", 45, r.cell_temperature.at(0), 44);
check("dc", 45, r.dc.at(0).p_mp, 194.6769117568705);
}
{auto& r=chain.results.at(2);
check("ac", 34, r.ac, 87.35413093582369);
check("effective_irradiance", 46, r.effective_irradiance.at(0), 380);
check("cell_temperature", 46, r.cell_temperature.at(0), 35);
check("dc", 46, r.dc.at(0).p_mp, 91.44848968389749);
}
{auto& r=chain.results.at(3);
check("ac", 35, r.ac, -0.02);
check("effective_irradiance", 47, r.effective_irradiance.at(0), 0);
check("cell_temperature", 47, r.cell_temperature.at(0), 20);
check("dc", 47, r.dc.at(0).p_mp, -0.0);
}
}
}
