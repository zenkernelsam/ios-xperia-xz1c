// _builtins_bind @ 0x1003afcf8
__int64 __fastcall builtins_bind(__int64 a1, _QWORD *a2)
{
  __int64 v3; // x20
  __int64 v4; // x0
  __int64 v5; // x22
  __int64 v6; // x1
  __int64 v7; // x23
  __int64 v8; // x1
  __int64 v9; // x0
  __int64 v10; // x20
  __int64 v11; // x1
  __int64 v12; // x21
  __int64 v13; // x0
  __int64 v14; // x0
  __int64 v15; // x1
  __int64 v16; // x0
  __int64 v17; // x1
  const char **v18; // x20
  char v19; // w8
  char v20; // w21
  const char *v21; // x19
  __int64 v22; // x0
  __int64 v23; // x1
  __int64 v24; // x0
  __int64 v25; // x1
  __int64 v26; // x1
  __int64 v27; // x20
  __int64 v28; // x1
  __int64 v29; // x21
  __int64 v30; // x0
  __int64 v31; // x1
  __int64 v32; // x0
  __int64 v33; // x1
  __int64 v34; // x20
  __int64 v35; // x1
  __int64 v36; // x21
  __int64 v37; // x0
  __int64 v38; // x1
  __int64 v39; // x1
  __int64 v40; // x27
  __int64 v41; // x1
  __int64 v42; // x25
  __int64 v43; // x1
  char v44; // w26
  __int64 v45; // x20
  __int64 v46; // x1
  __int64 v47; // x21
  __int64 v48; // x0
  __int64 v49; // x0
  __int64 v50; // x1
  __int64 v51; // x0
  __int64 v52; // x1
  __int64 v53; // x20
  __int64 v54; // x1
  __int64 v55; // x21
  __int64 v56; // x0
  __int64 v57; // x1
  __int64 v58; // x20
  __int64 v59; // x1
  __int64 v60; // x21
  __int64 v61; // x0
  __int64 v62; // x0
  __int64 v63; // x1
  __int64 v64; // x0
  __int64 v65; // x1
  __int64 v66; // x0
  __int64 v67; // x1
  __int64 v68; // x0
  __int64 v69; // x1
  __int64 v70; // x19
  __int64 v71; // x1
  __int64 v72; // x25
  __int64 v73; // x0
  __int64 v74; // x1
  __int64 v75; // x19
  __int64 v76; // x1
  __int64 v77; // x25
  __int64 v78; // x0
  __int64 v79; // x1
  __int64 v80; // x19
  __int64 v81; // x1
  __int64 v82; // x25
  __int64 v83; // x0
  __int64 v84; // x0
  __int64 v85; // x1
  __int64 v86; // x19
  __int64 v87; // x1
  __int64 v88; // x25
  __int64 v89; // x0
  __int64 v90; // x1
  __int64 v91; // x19
  __int64 v92; // x1
  __int64 v93; // x25
  __int64 v94; // x0
  __int64 v95; // x1
  __int64 v96; // x19
  __int64 v97; // x1
  __int64 v98; // x25
  __int64 v99; // x21
  __int64 v100; // x1
  __int64 v101; // x20
  __int64 v102; // x0
  __int64 v103; // x1
  __int64 v104; // x0
  __int64 v105; // x1
  __int64 v106; // x19
  __int64 v107; // x1
  __int64 v108; // x25
  __int64 v109; // x1
  __int64 v110; // x27
  __int64 v111; // x0
  __int64 v112; // x1
  __int64 v113; // x0
  __int64 v114; // x1
  __int64 v115; // x20
  __int64 v116; // x1
  __int64 v117; // x25
  __int64 v118; // x0
  __int64 v119; // x1
  __int64 v120; // x0
  __int64 v121; // x1
  __int64 v122; // x1
  const char **v123; // x20
  char v124; // w21
  const char *v125; // x19
  __int64 v126; // x0
  __int64 v127; // x1
  __int64 v128; // x0
  __int64 v129; // x1
  __int64 v130; // x1
  __int64 v131; // x20
  __int64 v132; // x1
  __int64 v133; // x21
  __int64 v134; // x26
  __int64 v135; // x1
  __int64 v136; // x27
  __int64 v137; // x19
  __int64 v138; // x1
  __int64 v139; // x25
  __int64 v140; // x0
  __int64 v141; // x1
  __int64 v142; // x0
  __int64 v143; // x1
  __int64 v144; // x0
  __int64 v145; // x1
  __int64 v146; // x19
  __int64 v147; // x1
  __int64 v148; // x28
  __int64 v149; // x0
  __int64 v150; // x1
  __int64 v151; // x0
  __int64 v152; // x1
  __int64 v153; // x19
  __int64 v154; // x1
  __int64 v155; // x28
  __int64 v156; // x0
  __int64 v157; // x1
  __int64 v158; // x19
  __int64 v159; // x1
  __int64 v160; // x28
  __int64 v161; // x0
  __int64 v162; // x1
  __int64 v163; // x0
  __int64 v164; // x1
  __int64 v165; // x19
  __int64 v166; // x1
  __int64 v167; // x26
  __int64 v168; // x0
  __int64 v169; // x1
  __int64 v170; // x19
  __int64 v171; // x1
  __int64 v172; // x20
  __int64 v173; // x21
  __int64 v174; // x1
  __int64 v175; // x24
  __int64 v176; // x0
  __int64 v177; // x1
  __int64 v178; // x0
  __int64 v179; // x1
  __int64 v180; // x0
  __int64 v181; // x1
  __int64 v182; // x0
  __int64 v183; // x1
  __int64 v184; // x1
  __int64 v185; // x19
  __int64 v186; // x1
  __int64 v187; // x20
  __int64 v188; // x21
  __int64 v189; // x1
  __int64 v190; // x22
  __int64 v191; // x0
  __int64 v192; // x1
  __int64 v193; // x21
  __int64 v194; // x23
  __int64 v195; // x1
  __int64 v196; // x24
  __int64 v197; // x0
  __int64 v198; // x1
  __int64 v199; // x0
  __int64 v200; // x1
  __int64 v201; // x1
  __int64 v202; // x1
  __int64 v204; // [xsp+0h] [xbp-E0h]
  __int64 v205; // [xsp+8h] [xbp-D8h]
  __int64 v206; // [xsp+10h] [xbp-D0h]
  __int64 v207; // [xsp+10h] [xbp-D0h]
  __int64 v208; // [xsp+18h] [xbp-C8h]
  __int64 v209; // [xsp+20h] [xbp-C0h]
  __int64 v210; // [xsp+28h] [xbp-B8h]
  _QWORD *v211; // [xsp+30h] [xbp-B0h]
  __int64 v212; // [xsp+38h] [xbp-A8h]
  __int64 v213; // [xsp+40h] [xbp-A0h]
  __int64 v214; // [xsp+48h] [xbp-98h] BYREF
  __int64 v215; // [xsp+50h] [xbp-90h]
  const char *v216; // [xsp+58h] [xbp-88h] BYREF
  __int64 v217; // [xsp+60h] [xbp-80h]
  __int64 v218; // [xsp+68h] [xbp-78h]
  const char *v219; // [xsp+70h] [xbp-70h] BYREF
  __int64 v220; // [xsp+78h] [xbp-68h]
  __int64 v221; // [xsp+80h] [xbp-60h]

  v3 = locfile_init(a1, "<builtin>", aDefHaltErrorHa, 9622);
  if ( (unsigned int)jq_parse_library(v3, &v214) )
    sub_1005224C8();
  v211 = a2;
  v4 = locfile_free(v3);
  v209 = v215;
  v210 = v214;
  v5 = gen_noop(v4);
  v7 = v6;
  v216 = "empty";
  v217 = gen_op_simple(19);
  v218 = v8;
  v219 = "not";
  v9 = jv_false();
  v10 = gen_const(v9);
  v12 = v11;
  v13 = jv_true();
  v14 = gen_const(v13);
  v16 = gen_condbranch(v10, v12, v14, v15);
  v220 = v16;
  v221 = v17;
  v18 = &v216;
  v19 = 1;
  do
  {
    v20 = v19;
    v21 = *v18;
    v22 = gen_noop(v16);
    v24 = gen_function(v21, v22, v23, v18[1], v18[2]);
    v16 = block_join(v5, v7, v24, v25);
    v5 = v16;
    v7 = v26;
    v19 = 0;
    v18 = &v219;
  }
  while ( (v20 & 1) != 0 );
  v216 = "path";
  v27 = gen_op_simple(25);
  v29 = v28;
  v30 = gen_noop(v27);
  v32 = gen_call("arg", v30, v31);
  v34 = block_join(v27, v29, v32, v33);
  v36 = v35;
  v37 = gen_op_simple(26);
  v217 = block_join(v34, v36, v37, v38);
  v218 = v39;
  v219 = "last";
  v40 = gen_op_var_fresh(8);
  v42 = v41;
  v213 = v41;
  v204 = gen_op_var_fresh(8);
  v212 = v43;
  v44 = 1;
  v45 = gen_op_simple(1);
  v47 = v46;
  v48 = jv_null();
  v49 = gen_const(v48);
  v51 = block_join(v45, v47, v49, v50);
  v208 = v40;
  v53 = block_join(v51, v52, v40, v42);
  v55 = v54;
  v56 = gen_op_simple(1);
  v58 = block_join(v53, v55, v56, v57);
  v60 = v59;
  v61 = jv_true();
  v62 = gen_const(v61);
  v64 = block_join(v58, v60, v62, v63);
  v66 = block_join(v64, v65, v204, v212);
  v205 = v67;
  v206 = v66;
  v68 = gen_noop(v66);
  v70 = gen_call("arg", v68, v69);
  v72 = v71;
  v73 = gen_op_simple(1);
  v75 = block_join(v70, v72, v73, v74);
  v77 = v76;
  v78 = gen_op_bound(8, v40, v213);
  v80 = block_join(v75, v77, v78, v79);
  v82 = v81;
  v83 = jv_false();
  v84 = gen_const(v83);
  v86 = block_join(v80, v82, v84, v85);
  v88 = v87;
  v89 = gen_op_bound(8, v204, v212);
  v91 = block_join(v86, v88, v89, v90);
  v93 = v92;
  v94 = gen_op_simple(19);
  v96 = block_join(v91, v93, v94, v95);
  v98 = v97;
  v99 = gen_op_simple(19);
  v101 = v100;
  v102 = gen_op_target(14, v96, v98);
  v104 = block_join(v206, v205, v102, v103);
  v106 = block_join(v104, v105, v96, v98);
  v207 = v107;
  v108 = gen_op_bound(7, v204, v212);
  v110 = v109;
  v111 = gen_op_target(18, v99, v101);
  v113 = block_join(v108, v110, v111, v112);
  v115 = block_join(v113, v114, v99, v101);
  v117 = v116;
  v118 = gen_op_bound(7, v208, v213);
  v120 = block_join(v115, v117, v118, v119);
  v220 = block_join(v106, v207, v120, v121);
  v221 = v122;
  v123 = &v216;
  do
  {
    v124 = v44;
    v125 = *v123;
    v126 = gen_param("arg");
    v128 = gen_function(v125, v126, v127, v123[1], v123[2]);
    v5 = block_join(v5, v7, v128, v129);
    v7 = v130;
    v44 = 0;
    v123 = &v219;
  }
  while ( (v124 & 1) != 0 );
  v131 = gen_op_var_fresh(8);
  v133 = v132;
  v134 = gen_op_var_fresh(8);
  v136 = v135;
  v137 = gen_op_simple(1);
  v139 = v138;
  v140 = gen_noop(v137);
  v142 = gen_call("start", v140, v141);
  v144 = block_join(v137, v139, v142, v143);
  v146 = block_join(v144, v145, v134, v136);
  v148 = v147;
  v149 = gen_noop(v146);
  v151 = gen_call("end", v149, v150);
  v153 = block_join(v146, v148, v151, v152);
  v155 = v154;
  v156 = gen_op_simple(1);
  v158 = block_join(v153, v155, v156, v157);
  v160 = v159;
  v161 = gen_op_bound(6, v134, v136);
  v163 = block_join(v158, v160, v161, v162);
  v165 = block_join(v163, v164, v131, v133);
  v167 = v166;
  v168 = gen_op_bound(22, v131, v133);
  v170 = block_join(v165, v167, v168, v169);
  v172 = v171;
  v173 = gen_param("start");
  v175 = v174;
  v176 = gen_param("end");
  v178 = block_join(v173, v175, v176, v177);
  v180 = gen_function("range", v178, v179, v170, v172);
  v182 = block_join(v5, v7, v180, v181);
  v214 = block_join(v182, v183, v210, v209);
  v215 = v184;
  v185 = gen_cbinding(&off_10072E370, 136, v214, v184);
  v187 = v186;
  v214 = v185;
  v215 = v186;
  v188 = block_list_funcs();
  v190 = v189;
  v191 = jv_string("builtins/0");
  v193 = jv_array_append(v188, v190, v191, v192);
  v194 = gen_noop(v193);
  v196 = v195;
  v197 = gen_const(v193);
  v199 = gen_function("builtins", v194, v196, v197, v198);
  v214 = block_join(v185, v187, v199, v200);
  v215 = v201;
  *v211 = block_bind_referenced();
  v211[1] = v202;
  return 0;
}
