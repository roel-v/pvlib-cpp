{
auto values=prilliman({0.0, 1.0, 3.0, 6.0, 10.0, missing, 21.0, 27.0}, {0.0, 1.0, 2.0, 3.0, 2.0, 1.0, 2.0, missing}, 1);
check("prilliman", 0, values.at(0), 0.0);
check("prilliman", 1, values.at(1), 0.0);
check("prilliman", 2, values.at(2), 0.5390970226351341);
check("prilliman", 3, values.at(3), 1.5077809879879953);
check("prilliman", 4, values.at(4), 2.895146589364245);
check("prilliman", 5, values.at(5), 4.706480041818404);
check("prilliman", 6, values.at(6), 4.792250039944425);
check("prilliman", 7, values.at(7), missing);
}
{
auto values=prilliman({0.0, 1.0, 3.0, 6.0, 10.0, 15.0, 21.0, 27.0}, {0.0, 1.0, 2.0, 3.0, 2.0, 1.0, 2.0, 3.0}, 5);
check("prilliman", 8, values.at(0), 0.0);
check("prilliman", 9, values.at(1), 0.0);
check("prilliman", 10, values.at(2), 0.6864425630277639);
check("prilliman", 11, values.at(3), 2.1429078638770758);
check("prilliman", 12, values.at(4), 4.304423151682141);
check("prilliman", 13, values.at(5), 7.415996305980953);
check("prilliman", 14, values.at(6), 11.986776040425417);
check("prilliman", 15, values.at(7), 17.667530969623623);
}
{
auto values=prilliman({0.0, 1.0, 3.0, 6.0, 10.0, 15.0, 21.0, 27.0}, {0.0, 1.0, 2.0, 3.0, 2.0, 1.0, 2.0, 3.0}, 7);
check("prilliman", 16, values.at(0), 0.0);
check("prilliman", 17, values.at(1), 0.0);
check("prilliman", 18, values.at(2), 0.7496893173006953);
check("prilliman", 19, values.at(3), 2.542563907639016);
check("prilliman", 20, values.at(4), 5.249067951902085);
check("prilliman", 21, values.at(5), 8.907121201911162);
check("prilliman", 22, values.at(6), 13.748446586503478);
check("prilliman", 23, values.at(7), 19.627691722917046);
}
{
auto values=prilliman({0.0, 1.0, 3.0, 6.0, 10.0, 15.0, 21.0, 27.0}, {0.0, 1.0, 2.0, 3.0, 2.0, 1.0, 2.0, 3.0}, 20);
check("prilliman", 24, values.at(0), 0.0);
check("prilliman", 25, values.at(1), 1.0);
check("prilliman", 26, values.at(2), 3.0);
check("prilliman", 27, values.at(3), 6.0);
check("prilliman", 28, values.at(4), 10.0);
check("prilliman", 29, values.at(5), 15.0);
check("prilliman", 30, values.at(6), 21.0);
check("prilliman", 31, values.at(7), 27.0);
}
{
auto values=prilliman({0.0, 1.0, 3.0, 6.0, 10.0, 15.0, 21.0, 27.0}, {0.0, 1.0, 2.0, 3.0, 2.0, 1.0, 2.0, 3.0}, 30);
check("prilliman", 32, values.at(0), 0.0);
check("prilliman", 33, values.at(1), 1.0);
check("prilliman", 34, values.at(2), 3.0);
check("prilliman", 35, values.at(3), 6.0);
check("prilliman", 36, values.at(4), 10.0);
check("prilliman", 37, values.at(5), 15.0);
check("prilliman", 38, values.at(6), 21.0);
check("prilliman", 39, values.at(7), 27.0);
}
{
auto values=fuentes({{0, 1000, 20, 1}, {3600, 1000, 20, 1}, {7200, 1000, 20, 1}}, 45);
check("fuentes", 0, values.at(0), 48.04184255985865);
check("fuentes", 1, values.at(1), 51.84547131312195);
check("fuentes", 2, values.at(2), 51.846427911242756);
}
{
auto values=fuentes({{0, 0.0, 15, 0}, {300, 222.66356332907066, 16, 1}, {600, 431.4829847437827, 17, 2}, {900, 613.4748840210007, 18, 3}, {1200, 757.3238863271068, 19, 4}, {1500, 854.0861574200276, 20, 5}, {1831, 897.745487943649, 21, 0}, {2131, 885.5873521865433, 22, 1}, {2431, 818.3676841431136, 23, 2}, {2731, 700.2658771991291, 24, 3}, {3031, 538.6249296935608, 25, 4}, {3331, 343.4948928470985, 26, 5}, {3631, 127.00800725388049, 27, 0}, {3931, 0.0, 28, 1}, {4231, 0.0, 29, 2}, {4531, 0.0, 30, 3}, {4831, 0.0, 31, 4}, {5131, 0.0, 32, 5}}, 49);
check("fuentes", 3, values.at(0), 17.609163523105508);
check("fuentes", 4, values.at(1), 17.993656702960152);
check("fuentes", 5, values.at(2), 21.998126115134426);
check("fuentes", 6, values.at(3), 27.316837621314846);
check("fuentes", 7, values.at(4), 32.346996179482176);
check("fuentes", 8, values.at(5), 35.99815129240881);
check("fuentes", 9, values.at(6), 46.168693028043606);
check("fuentes", 10, values.at(7), 49.99240517364831);
check("fuentes", 11, values.at(8), 49.820119427371765);
check("fuentes", 12, values.at(9), 47.25373570538818);
check("fuentes", 13, values.at(10), 43.3853897137912);
check("fuentes", 14, values.at(11), 38.665056411555724);
check("fuentes", 15, values.at(12), 38.26583152492418);
check("fuentes", 16, values.at(13), 34.32785664900115);
check("fuentes", 17, values.at(14), 31.098218205933676);
check("fuentes", 18, values.at(15), 29.790454021288838);
check("fuentes", 19, values.at(16), 29.722074528148312);
check("fuentes", 20, values.at(17), 30.36481782617585);
}
{
auto values=fuentes({{0, 0.0, 15, 0}, {60, 222.66356332907066, 16, 1}, {120, 431.4829847437827, 17, 2}, {180, 613.4748840210007, 18, 3}, {240, 757.3238863271068, 19, 4}, {300, 854.0861574200276, 20, 5}, {391, 897.745487943649, 21, 0}, {451, 885.5873521865433, 22, 1}, {511, 818.3676841431136, 23, 2}, {571, 700.2658771991291, 24, 3}, {631, 538.6249296935608, 25, 4}, {691, 343.4948928470985, 26, 5}, {751, 127.00800725388049, 27, 0}, {811, 0.0, 28, 1}, {871, 0.0, 29, 2}, {931, 0.0, 30, 3}, {991, 0.0, 31, 4}, {1051, 0.0, 32, 5}}, 42);
check("fuentes", 21, values.at(0), 19.32641316322855);
check("fuentes", 22, values.at(1), 19.12098852464777);
check("fuentes", 23, values.at(2), 19.90468680924829);
check("fuentes", 24, values.at(3), 21.47078275284491);
check("fuentes", 25, values.at(4), 23.532369555005744);
check("fuentes", 26, values.at(5), 25.74461608178251);
check("fuentes", 27, values.at(6), 30.323024239225447);
check("fuentes", 28, values.at(7), 32.7305497884351);
check("fuentes", 29, values.at(8), 34.4526064327228);
check("fuentes", 30, values.at(9), 35.41041495650177);
check("fuentes", 31, values.at(10), 35.592814935540446);
check("fuentes", 32, values.at(11), 34.99299349507959);
check("fuentes", 33, values.at(12), 35.036875274111026);
check("fuentes", 34, values.at(13), 34.14112397559393);
check("fuentes", 35, values.at(14), 33.10112528567112);
check("fuentes", 36, values.at(15), 32.33181474687808);
check("fuentes", 37, values.at(16), 31.869865762627114);
check("fuentes", 38, values.at(17), 31.712196164372017);
}
{
auto values=combine_loss_factors({-1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10}, {{{0, 0.1}, {5, 0.1}, {10, 0.2}}, {{0, 0.05}, {10, 0.05}}, {{0, 0.02}, {4, missing}, {9, 0.02}}}, "ffill");
check("combine_loss_factors", 0, values.at(0), missing);
check("combine_loss_factors", 1, values.at(1), 0.16210000000000002);
check("combine_loss_factors", 2, values.at(2), 0.16210000000000002);
check("combine_loss_factors", 3, values.at(3), 0.16210000000000002);
check("combine_loss_factors", 4, values.at(4), 0.16210000000000002);
check("combine_loss_factors", 5, values.at(5), missing);
check("combine_loss_factors", 6, values.at(6), missing);
check("combine_loss_factors", 7, values.at(7), missing);
check("combine_loss_factors", 8, values.at(8), missing);
check("combine_loss_factors", 9, values.at(9), missing);
check("combine_loss_factors", 10, values.at(10), 0.16210000000000002);
check("combine_loss_factors", 11, values.at(11), 0.2552);
}
{
auto values=combine_loss_factors({-1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10}, {{{0, 0.1}, {5, 0.1}, {10, 0.2}}, {{0, 0.05}, {10, 0.05}}, {{0, 0.02}, {4, missing}, {9, 0.02}}}, "bfill");
check("combine_loss_factors", 12, values.at(0), 0.16210000000000002);
check("combine_loss_factors", 13, values.at(1), 0.16210000000000002);
check("combine_loss_factors", 14, values.at(2), missing);
check("combine_loss_factors", 15, values.at(3), missing);
check("combine_loss_factors", 16, values.at(4), missing);
check("combine_loss_factors", 17, values.at(5), missing);
check("combine_loss_factors", 18, values.at(6), 0.16210000000000002);
check("combine_loss_factors", 19, values.at(7), 0.2552);
check("combine_loss_factors", 20, values.at(8), 0.2552);
check("combine_loss_factors", 21, values.at(9), 0.2552);
check("combine_loss_factors", 22, values.at(10), 0.2552);
check("combine_loss_factors", 23, values.at(11), missing);
}
{
auto values=combine_loss_factors({-1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10}, {{{0, 0.1}, {5, 0.1}, {10, 0.2}}, {{0, 0.05}, {10, 0.05}}, {{0, 0.02}, {4, missing}, {9, 0.02}}}, "nearest");
check("combine_loss_factors", 24, values.at(0), 0.16210000000000002);
check("combine_loss_factors", 25, values.at(1), 0.16210000000000002);
check("combine_loss_factors", 26, values.at(2), 0.16210000000000002);
check("combine_loss_factors", 27, values.at(3), missing);
check("combine_loss_factors", 28, values.at(4), missing);
check("combine_loss_factors", 29, values.at(5), missing);
check("combine_loss_factors", 30, values.at(6), missing);
check("combine_loss_factors", 31, values.at(7), missing);
check("combine_loss_factors", 32, values.at(8), 0.16210000000000002);
check("combine_loss_factors", 33, values.at(9), 0.2552);
check("combine_loss_factors", 34, values.at(10), 0.2552);
check("combine_loss_factors", 35, values.at(11), 0.2552);
}
{
auto values=combine_loss_factors({-1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10}, {{{0, 0.1}, {5, 0.1}, {10, 0.2}}, {{0, 0.05}, {10, 0.05}}, {{0, 0.02}, {4, missing}, {9, 0.02}}}, "exact");
check("combine_loss_factors", 36, values.at(0), missing);
check("combine_loss_factors", 37, values.at(1), 0.16210000000000002);
check("combine_loss_factors", 38, values.at(2), missing);
check("combine_loss_factors", 39, values.at(3), missing);
check("combine_loss_factors", 40, values.at(4), missing);
check("combine_loss_factors", 41, values.at(5), missing);
check("combine_loss_factors", 42, values.at(6), missing);
check("combine_loss_factors", 43, values.at(7), missing);
check("combine_loss_factors", 44, values.at(8), missing);
check("combine_loss_factors", 45, values.at(9), missing);
check("combine_loss_factors", 46, values.at(10), missing);
check("combine_loss_factors", 47, values.at(11), missing);
}
