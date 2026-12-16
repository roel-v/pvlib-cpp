{Input input;
input.push_back({1718989200.0,{{{"dni",500},{"dhi",100}}}});
input.push_back({1719003600.0,{{{"dni",780},{"dhi",120}}}});
input.push_back({1719018000.0,{{{"dni",200},{"dhi",40}}}});
chain.complete_irradiance(input); if(chain.results.size()!=3)return 1;
check("ghi", 0, chain.results.at(0).weather.at(0).at("ghi"), 518.1436700484867);
check("ghi", 1, chain.results.at(1).weather.at(0).at("ghi"), 840.9610849940634);
check("ghi", 2, chain.results.at(2).weather.at(0).at("ghi"), 99.78319679083893);
}
{Input input;
input.push_back({1718989200.0,{{{"ghi",500},{"dhi",100}}}});
input.push_back({1719003600.0,{{{"ghi",900},{"dhi",120}}}});
input.push_back({1719018000.0,{{{"ghi",80},{"dhi",40}}}});
chain.complete_irradiance(input); if(chain.results.size()!=3)return 1;
check("dni", 0, chain.results.at(0).weather.at(0).at("dni"), 478.30450231808754);
check("dni", 1, chain.results.at(1).weather.at(0).at("dni"), 843.873563584933);
check("dni", 2, chain.results.at(2).weather.at(0).at("dni"), 133.8168654310889);
}
{Input input;
input.push_back({1718989200.0,{{{"ghi",500},{"dni",500}}}});
input.push_back({1719003600.0,{{{"ghi",900},{"dni",780}}}});
input.push_back({1719018000.0,{{{"ghi",80},{"dni",200}}}});
chain.complete_irradiance(input); if(chain.results.size()!=3)return 1;
check("dhi", 0, chain.results.at(0).weather.at(0).at("dhi"), 81.85632995151337);
check("dhi", 1, chain.results.at(1).weather.at(0).at("dhi"), 179.0389150059366);
check("dhi", 2, chain.results.at(2).weather.at(0).at("dhi"), 20.216803209161064);
}
