auto q=fit_cec_sam("polySi", 46.6, 4.73, 58.3, 5.05, 0.0025, -0.19659, -0.43, 96);
check("cec.il", 0, q.il, 5.056069368378023);
check("cec.i0", 0, q.i0, 9.958811131185994e-11);
check("cec.rs", 0, q.rs, 1.0046641712280409);
check("cec.rsh", 0, q.rsh, 835.9279533766131);
check("cec.a", 0, q.a, 2.366390488664505);
check("cec.adjust", 0, q.adjust, 2.227010237103198);
