// _crypto_core_hchacha20 @ 0x100412d24
__int64 __fastcall crypto_core_hchacha20(
        int *a1,
        int *a2,
        int *a3,
        int *a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        __int64 a10,
        __int64 a11,
        __int64 a12)
{
  int v12; // w9
  int v13; // w10
  int v14; // w11
  int v15; // w13
  int v16; // w15
  int v17; // w19
  int v18; // w3
  int v19; // w17
  int v20; // w5
  int v21; // w7
  int v22; // w14
  int v23; // w16
  int v24; // w2
  int v25; // w4
  int v26; // w8
  int v27; // w6
  int v28; // w12
  int v29; // w9
  int v30; // w1
  unsigned __int64 v31; // t2
  int v32; // w2
  int v33; // w19
  int v34; // w9
  int v35; // w20
  int v36; // w5
  int v37; // w1
  int v38; // w19
  int v39; // w10
  int v40; // w2
  int v41; // w7
  int v42; // w15
  int v43; // w10
  int v44; // w4
  int v45; // w7
  int v46; // w15
  int v47; // w2
  int v48; // w11
  int v49; // w6
  int v50; // w14
  int v51; // w17
  int v52; // w11
  int v53; // w6
  int v54; // w14
  int v55; // w17
  int v56; // w21
  int v57; // w13
  int v58; // w12
  int v59; // w16
  int v60; // w3
  int v61; // w13
  int v62; // w12
  int v63; // w16
  int v64; // w3
  int v65; // w22
  int v66; // w9
  int v67; // w12
  int v68; // w14
  int v69; // w15
  int v70; // w10
  int v71; // w2
  int v72; // w16
  int v73; // w17
  int v74; // w11
  int v75; // w4
  int v76; // w5
  int v77; // w3
  int v78; // w13
  int v79; // w6
  int v80; // w7
  int v81; // w1

  if ( a4 )
  {
    v12 = *a4;
    v13 = a4[1];
    v14 = a4[2];
    v15 = a4[3];
  }
  else
  {
    v15 = 1797285236;
    v14 = 2036477234;
    v13 = 857760878;
    v12 = 1634760805;
  }
  v17 = *a3;
  v16 = a3[1];
  v19 = a3[2];
  v18 = a3[3];
  v20 = a3[4];
  v21 = a3[5];
  v22 = a3[6];
  v23 = a3[7];
  v24 = *a2;
  v25 = a2[1];
  v26 = 10;
  v27 = a2[2];
  v28 = a2[3];
  do
  {
    v29 = v17 + v12;
    v30 = v24 ^ v29;
    HIDWORD(v31) = v24 ^ v29;
    LODWORD(v31) = v24 ^ v29;
    v32 = (v31 >> 16) + v20;
    v33 = v32 ^ v17;
    HIDWORD(v31) = v33;
    LODWORD(v31) = v33;
    v34 = (v31 >> 20) + v29;
    LODWORD(v31) = v34 ^ __ROR4__(v30, 16);
    v35 = v31;
    HIDWORD(v31) = v31;
    v36 = (v31 >> 24) + v32;
    LODWORD(v31) = v36 ^ __ROR4__(v33, 20);
    v37 = v31;
    HIDWORD(v31) = v31;
    v38 = v31 >> 25;
    v39 = v16 + v13;
    v40 = v25 ^ v39;
    HIDWORD(v31) = v25 ^ v39;
    LODWORD(v31) = v25 ^ v39;
    v41 = (v31 >> 16) + v21;
    v42 = v41 ^ v16;
    HIDWORD(v31) = v42;
    LODWORD(v31) = v42;
    v43 = (v31 >> 20) + v39;
    LODWORD(v31) = v43 ^ __ROR4__(v40, 16);
    v44 = v31;
    HIDWORD(v31) = v31;
    v45 = (v31 >> 24) + v41;
    LODWORD(v31) = v45 ^ __ROR4__(v42, 20);
    v46 = v31;
    HIDWORD(v31) = v31;
    v47 = v31 >> 25;
    v48 = v19 + v14;
    v49 = v27 ^ v48;
    HIDWORD(v31) = v49;
    LODWORD(v31) = v49;
    v50 = (v31 >> 16) + v22;
    v51 = v50 ^ v19;
    HIDWORD(v31) = v51;
    LODWORD(v31) = v51;
    v52 = (v31 >> 20) + v48;
    LODWORD(v31) = v52 ^ __ROR4__(v49, 16);
    v53 = v31;
    HIDWORD(v31) = v31;
    v54 = (v31 >> 24) + v50;
    LODWORD(v31) = v54 ^ __ROR4__(v51, 20);
    v55 = v31;
    HIDWORD(v31) = v31;
    v56 = v31 >> 25;
    v57 = v18 + v15;
    v58 = v28 ^ v57;
    HIDWORD(v31) = v58;
    LODWORD(v31) = v58;
    v59 = (v31 >> 16) + v23;
    v60 = v59 ^ v18;
    HIDWORD(v31) = v60;
    LODWORD(v31) = v60;
    v61 = (v31 >> 20) + v57;
    LODWORD(v31) = v61 ^ __ROR4__(v58, 16);
    v62 = v31;
    HIDWORD(v31) = v31;
    v63 = (v31 >> 24) + v59;
    LODWORD(v31) = v63 ^ __ROR4__(v60, 20);
    v64 = v31;
    HIDWORD(v31) = v31;
    v65 = v31 >> 25;
    v66 = v47 + v34;
    LODWORD(v31) = v66 ^ __ROR4__(v62, 24);
    v67 = v31;
    HIDWORD(v31) = v31;
    v68 = (v31 >> 16) + v54;
    LODWORD(v31) = v68 ^ __ROR4__(v46, 25);
    v69 = v31;
    HIDWORD(v31) = v31;
    v12 = (v31 >> 20) + v66;
    LODWORD(v31) = v12 ^ __ROR4__(v67, 16);
    HIDWORD(v31) = v31;
    v28 = v31 >> 24;
    v22 = v28 + v68;
    LODWORD(v31) = v22 ^ __ROR4__(v69, 20);
    HIDWORD(v31) = v31;
    v16 = v31 >> 25;
    v70 = v56 + v43;
    LODWORD(v31) = v70 ^ __ROR4__(v35, 24);
    v71 = v31;
    HIDWORD(v31) = v31;
    v72 = (v31 >> 16) + v63;
    LODWORD(v31) = v72 ^ __ROR4__(v55, 25);
    v73 = v31;
    HIDWORD(v31) = v31;
    v13 = (v31 >> 20) + v70;
    LODWORD(v31) = v13 ^ __ROR4__(v71, 16);
    HIDWORD(v31) = v31;
    v24 = v31 >> 24;
    v23 = v24 + v72;
    LODWORD(v31) = v23 ^ __ROR4__(v73, 20);
    HIDWORD(v31) = v31;
    v19 = v31 >> 25;
    v74 = v65 + v52;
    LODWORD(v31) = v74 ^ __ROR4__(v44, 24);
    v75 = v31;
    HIDWORD(v31) = v31;
    v76 = (v31 >> 16) + v36;
    LODWORD(v31) = v76 ^ __ROR4__(v64, 25);
    v77 = v31;
    HIDWORD(v31) = v31;
    v14 = (v31 >> 20) + v74;
    LODWORD(v31) = v14 ^ __ROR4__(v75, 16);
    HIDWORD(v31) = v31;
    v25 = v31 >> 24;
    v20 = v25 + v76;
    LODWORD(v31) = v20 ^ __ROR4__(v77, 20);
    HIDWORD(v31) = v31;
    v18 = v31 >> 25;
    v78 = v38 + v61;
    LODWORD(v31) = v78 ^ __ROR4__(v53, 24);
    v79 = v31;
    HIDWORD(v31) = v31;
    v80 = (v31 >> 16) + v45;
    LODWORD(v31) = v80 ^ __ROR4__(v37, 25);
    v81 = v31;
    HIDWORD(v31) = v31;
    v15 = (v31 >> 20) + v78;
    LODWORD(v31) = v15 ^ __ROR4__(v79, 16);
    HIDWORD(v31) = v31;
    v27 = v31 >> 24;
    v21 = v27 + v80;
    LODWORD(v31) = v21 ^ __ROR4__(v81, 20);
    HIDWORD(v31) = v31;
    v17 = v31 >> 25;
    --v26;
  }
  while ( v26 );
  *a1 = v12;
  a1[1] = v13;
  a1[2] = v14;
  a1[3] = v15;
  a1[4] = v24;
  a1[5] = v25;
  a1[6] = v27;
  a1[7] = v28;
  return 0;
}
