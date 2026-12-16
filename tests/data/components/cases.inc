std::istringstream csv("Name,Power W,ADRCoefficients\nUnits,W,1\nkey,key,key\n\"A,B-1\",12.5,[1 2 3]\nA B.1,13,[3 2 1]\n"), pan("PVObject_=Module\n  Voc=49.9\n  Profile\n    Point=50.0,0.98\n  Cells=72\nEnd\n");
auto db=retrieve_sam(csv);auto obj=read_panond(pan).at("PVObject_");
require(db.names==Strings{"A_B_1", "A_B_1"});
require(db.fields==Strings{"Power_W", "ADRCoefficients"});
check("power",0,number(db.rows.at(0).at(0)),12.5);
require(std::get<Numbers>(db.rows.at(1).at(1))==Numbers{3.0, 2.0, 1.0});
check("voc",0,number(obj.at("Voc").value),49.9);
check("cells",0,std::get<long long>(obj.at("Cells").value),72);
require(std::get<Numbers>(obj.at("Profile").at("Point").value)==Numbers{50.0, 0.98});
if(argc==2){
{ auto lib=retrieve_sam("cecmod",root/"pvlib/data");
require(lib.fields==Strings{"Technology", "Bifacial", "STC", "PTC", "A_c", "Length", "Width", "N_s", "I_sc_ref", "V_oc_ref", "I_mp_ref", "V_mp_ref", "alpha_sc", "beta_oc", "T_NOCT", "a_ref", "I_L_ref", "I_o_ref", "R_s", "R_sh_ref", "Adjust", "gamma_r", "BIPV", "Version", "Date"});
require(lib.names.size()==21535);
require(lib.names.at(8116)=="Itek_Energy_LLC_iT_300_HE");}
{ auto lib=retrieve_sam("sandiamod",root/"pvlib/data");
require(lib.fields==Strings{"Vintage", "Area", "Material", "Cells_in_Series", "Parallel_Strings", "Isco", "Voco", "Impo", "Vmpo", "Aisc", "Aimp", "C0", "C1", "Bvoco", "Mbvoc", "Bvmpo", "Mbvmp", "N", "C2", "C3", "A0", "A1", "A2", "A3", "A4", "B0", "B1", "B2", "B3", "B4", "B5", "DTC", "FD", "A", "B", "C4", "C5", "IXO", "IXXO", "C6", "C7", "Notes"});
require(lib.names.size()==523);
require(lib.names.at(517)=="Canadian_Solar_CS6X_300M__2013_");}
{ auto lib=retrieve_sam("adrinverter",root/"pvlib/data");
require(lib.fields==Strings{"Manufacturer", "Model", "Source", "Vac", "Vintage", "Pacmax", "Pnom", "Vnom", "Vmin", "Vmax", "ADRCoefficients", "Pnt", "Vdcmax", "Idcmax", "MPPTLow", "MPPTHi", "TambLow", "TambHi", "Weight", "PacFitErrMax", "YearOfData"});
require(lib.names.size()==4615);
require(lib.names.at(7)=="Sainty_Solar__SSI_4K4U_240V__CEC_2011_");}
{ auto lib=retrieve_sam("cecinverter",root/"pvlib/data");
require(lib.fields==Strings{"Vac", "Pso", "Paco", "Pdco", "Vdco", "C0", "C1", "C2", "C3", "Pnt", "Vdcmax", "Idcmax", "Mppt_low", "Mppt_high", "CEC_Date", "CEC_Type"});
require(lib.names.size()==3264);
require(lib.names.at(9)=="ABB__PVI_3_0_OUTD_S_US__208V_");}
{ auto lib=retrieve_sam("sandiainverter",root/"pvlib/data");
require(lib.fields==Strings{"Vac", "Pso", "Paco", "Pdco", "Vdco", "C0", "C1", "C2", "C3", "Pnt", "Vdcmax", "Idcmax", "Mppt_low", "Mppt_high", "CEC_Date", "CEC_Type"});
require(lib.names.size()==3264);
require(lib.names.at(9)=="ABB__PVI_3_0_OUTD_S_US__208V_");}
}
