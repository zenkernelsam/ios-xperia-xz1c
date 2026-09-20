// _Twofish_encrypt @ 0x1003facb4
_DWORD *__fastcall Twofish_encrypt(_DWORD *result, _DWORD *a2, __int64 a3)
{
  unsigned int v3; // w12
  unsigned int v4; // w11
  int v5; // w15
  int v6; // w16
  int v7; // w17
  int v8; // w14
  unsigned int v9; // w1
  unsigned __int64 v10; // t2
  unsigned int v11; // w13
  int v12; // w15
  int v13; // w16
  int v14; // w12
  unsigned int v15; // w17
  unsigned int v16; // w11
  int v17; // w15
  int v18; // w16
  int v19; // w14
  unsigned int v20; // w17
  int v21; // w15
  int v22; // w16
  int v23; // w13
  int v24; // w16
  int v25; // w17
  int v26; // w15
  unsigned int v27; // w12
  unsigned int v28; // w11
  int v29; // w16
  int v30; // w17
  int v31; // w12
  unsigned int v32; // w14
  unsigned int v33; // w13
  int v34; // w16
  int v35; // w17
  int v36; // w14
  unsigned int v37; // w16
  int v38; // w11
  int v39; // w17
  int v40; // w15
  unsigned int v41; // w12
  unsigned int v42; // w11
  int v43; // w13
  int v44; // w17
  int v45; // w12
  unsigned int v46; // w14
  unsigned int v47; // w13
  int v48; // w16
  int v49; // w17
  int v50; // w14
  unsigned int v51; // w16
  int v52; // w11
  int v53; // w17
  int v54; // w15
  unsigned int v55; // w12
  unsigned int v56; // w11
  int v57; // w13
  int v58; // w17
  int v59; // w12
  unsigned int v60; // w14
  unsigned int v61; // w13
  int v62; // w16
  int v63; // w17
  int v64; // w14
  unsigned int v65; // w11
  int v66; // w16
  int v67; // w17
  int v68; // w15
  unsigned int v69; // w1
  unsigned int v70; // w12
  int v71; // w16
  int v72; // w17
  int v73; // w13
  unsigned int v74; // w14
  unsigned int v75; // w11
  int v76; // w14
  int v77; // w16
  unsigned int v78; // w12
  int v79; // w14
  int v80; // w8
  int v81; // w9
  int v82; // w8
  int v83; // w14
  int v84; // w10
  int v85; // w12

  v3 = result[1024] ^ *a2;
  v4 = result[1025] ^ a2[1];
  v5 = result[1027] ^ a2[3];
  v6 = result[BYTE1(v3) + 256]
     ^ result[(unsigned __int8)(*((_BYTE *)result + 4096) ^ *(_BYTE *)a2)]
     ^ result[BYTE2(v3) + 512]
     ^ result[HIBYTE(v3) + 768];
  v7 = result[(unsigned __int8)(*((_BYTE *)result + 4100) ^ *((_BYTE *)a2 + 4)) + 256]
     ^ result[HIBYTE(v4)]
     ^ result[BYTE1(v4) + 512]
     ^ result[BYTE2(v4) + 768];
  v8 = result[1026] ^ a2[2] ^ (v7 + v6 + result[1032]);
  HIDWORD(v10) = v8;
  LODWORD(v10) = v8;
  v9 = v10 >> 1;
  v11 = (v6 + 2 * v7 + result[1033]) ^ __ROR4__(v5, 31);
  v12 = result[BYTE1(v9) + 256] ^ result[(unsigned __int8)v9] ^ result[BYTE2(v9) + 512] ^ result[HIBYTE(v9) + 768];
  v13 = result[(unsigned __int8)v11 + 256] ^ result[HIBYTE(v11)] ^ result[BYTE1(v11) + 512] ^ result[BYTE2(v11) + 768];
  v14 = (v13 + v12 + result[1034]) ^ v3;
  HIDWORD(v10) = v14;
  LODWORD(v10) = v14;
  v15 = v10 >> 1;
  v16 = (v12 + 2 * v13 + result[1035]) ^ __ROR4__(v4, 31);
  v17 = result[BYTE1(v15) + 256] ^ result[(unsigned __int8)v15] ^ result[BYTE2(v15) + 512] ^ result[HIBYTE(v15) + 768];
  v18 = result[(unsigned __int8)v16 + 256] ^ result[HIBYTE(v16)] ^ result[BYTE1(v16) + 512] ^ result[BYTE2(v16) + 768];
  LODWORD(v10) = (v18 + v17 + result[1036]) ^ __ROR4__(v8, 1);
  v19 = v10;
  HIDWORD(v10) = v10;
  v20 = v10 >> 1;
  v21 = v17 + 2 * v18 + result[1037];
  v22 = result[(unsigned __int8)(v10 >> 1)];
  LODWORD(v10) = __ROR4__(v11, 31);
  v23 = v21 ^ v10;
  v24 = result[BYTE1(v20) + 256] ^ v22 ^ result[BYTE2(v20) + 512] ^ result[HIBYTE(v20) + 768];
  v25 = result[(unsigned __int8)(v21 ^ v10) + 256]
      ^ result[(v21 ^ (unsigned int)v10) >> 24]
      ^ result[(unsigned __int8)((unsigned __int16)(v21 ^ v10) >> 8) + 512]
      ^ result[(unsigned __int8)((v21 ^ (unsigned int)v10) >> 16) + 768];
  LODWORD(v10) = (v25 + result[1038] + v24) ^ __ROR4__(v14, 1);
  v26 = v10;
  HIDWORD(v10) = v10;
  v27 = v10 >> 1;
  v28 = (v24 + 2 * v25 + result[1039]) ^ __ROR4__(v16, 31);
  v29 = result[BYTE1(v27) + 256] ^ result[(unsigned __int8)v27] ^ result[BYTE2(v27) + 512] ^ result[HIBYTE(v27) + 768];
  v30 = result[(unsigned __int8)v28 + 256] ^ result[HIBYTE(v28)] ^ result[BYTE1(v28) + 512] ^ result[BYTE2(v28) + 768];
  LODWORD(v10) = (v30 + v29 + result[1040]) ^ __ROR4__(v19, 1);
  v31 = v10;
  HIDWORD(v10) = v10;
  v32 = v10 >> 1;
  v33 = (v29 + 2 * v30 + result[1041]) ^ __ROR4__(v23, 31);
  v34 = result[BYTE1(v32) + 256] ^ result[(unsigned __int8)v32] ^ result[BYTE2(v32) + 512] ^ result[HIBYTE(v32) + 768];
  v35 = result[(unsigned __int8)v33 + 256] ^ result[HIBYTE(v33)] ^ result[BYTE1(v33) + 512] ^ result[BYTE2(v33) + 768];
  LODWORD(v10) = (v35 + result[1042] + v34) ^ __ROR4__(v26, 1);
  v36 = v10;
  HIDWORD(v10) = v10;
  v37 = (v34 + 2 * v35 + result[1043]) ^ __ROR4__(v28, 31);
  v38 = result[(unsigned __int8)((unsigned __int16)(v10 >> 1) >> 8) + 256]
      ^ result[(unsigned __int8)(v10 >> 1)]
      ^ result[(unsigned __int8)((unsigned int)(v10 >> 1) >> 16) + 512]
      ^ result[((unsigned int)(v10 >> 1) >> 24) + 768];
  v39 = result[(unsigned __int8)v37 + 256] ^ result[HIBYTE(v37)] ^ result[BYTE1(v37) + 512] ^ result[BYTE2(v37) + 768];
  LODWORD(v10) = (v39 + v38 + result[1044]) ^ __ROR4__(v31, 1);
  v40 = v10;
  HIDWORD(v10) = v10;
  v41 = v10 >> 1;
  v42 = (v38 + 2 * v39 + result[1045]) ^ __ROR4__(v33, 31);
  v43 = result[BYTE1(v41) + 256] ^ result[(unsigned __int8)v41] ^ result[BYTE2(v41) + 512] ^ result[HIBYTE(v41) + 768];
  v44 = result[(unsigned __int8)v42 + 256] ^ result[HIBYTE(v42)] ^ result[BYTE1(v42) + 512] ^ result[BYTE2(v42) + 768];
  LODWORD(v10) = (v44 + result[1046] + v43) ^ __ROR4__(v36, 1);
  v45 = v10;
  HIDWORD(v10) = v10;
  v46 = v10 >> 1;
  v47 = (v43 + 2 * v44 + result[1047]) ^ __ROR4__(v37, 31);
  v48 = result[BYTE1(v46) + 256] ^ result[(unsigned __int8)v46] ^ result[BYTE2(v46) + 512] ^ result[HIBYTE(v46) + 768];
  v49 = result[(unsigned __int8)v47 + 256] ^ result[HIBYTE(v47)] ^ result[BYTE1(v47) + 512] ^ result[BYTE2(v47) + 768];
  LODWORD(v10) = (v49 + v48 + result[1048]) ^ __ROR4__(v40, 1);
  v50 = v10;
  HIDWORD(v10) = v10;
  v51 = (v48 + 2 * v49 + result[1049]) ^ __ROR4__(v42, 31);
  v52 = result[(unsigned __int8)((unsigned __int16)(v10 >> 1) >> 8) + 256]
      ^ result[(unsigned __int8)(v10 >> 1)]
      ^ result[(unsigned __int8)((unsigned int)(v10 >> 1) >> 16) + 512]
      ^ result[((unsigned int)(v10 >> 1) >> 24) + 768];
  v53 = result[(unsigned __int8)v51 + 256] ^ result[HIBYTE(v51)] ^ result[BYTE1(v51) + 512] ^ result[BYTE2(v51) + 768];
  LODWORD(v10) = (v53 + result[1050] + v52) ^ __ROR4__(v45, 1);
  v54 = v10;
  HIDWORD(v10) = v10;
  v55 = v10 >> 1;
  v56 = (v52 + 2 * v53 + result[1051]) ^ __ROR4__(v47, 31);
  v57 = result[BYTE1(v55) + 256] ^ result[(unsigned __int8)v55] ^ result[BYTE2(v55) + 512] ^ result[HIBYTE(v55) + 768];
  v58 = result[(unsigned __int8)v56 + 256] ^ result[HIBYTE(v56)] ^ result[BYTE1(v56) + 512] ^ result[BYTE2(v56) + 768];
  LODWORD(v10) = (v58 + v57 + result[1052]) ^ __ROR4__(v50, 1);
  v59 = v10;
  HIDWORD(v10) = v10;
  v60 = v10 >> 1;
  v61 = (v57 + 2 * v58 + result[1053]) ^ __ROR4__(v51, 31);
  v62 = result[BYTE1(v60) + 256] ^ result[(unsigned __int8)v60] ^ result[BYTE2(v60) + 512] ^ result[HIBYTE(v60) + 768];
  v63 = result[(unsigned __int8)v61 + 256] ^ result[HIBYTE(v61)] ^ result[BYTE1(v61) + 512] ^ result[BYTE2(v61) + 768];
  LODWORD(v10) = (v63 + result[1054] + v62) ^ __ROR4__(v54, 1);
  v64 = v10;
  HIDWORD(v10) = v10;
  v65 = (v62 + 2 * v63 + result[1055]) ^ __ROR4__(v56, 31);
  v66 = result[(unsigned __int8)((unsigned __int16)(v10 >> 1) >> 8) + 256]
      ^ result[(unsigned __int8)(v10 >> 1)]
      ^ result[(unsigned __int8)((unsigned int)(v10 >> 1) >> 16) + 512]
      ^ result[((unsigned int)(v10 >> 1) >> 24) + 768];
  v67 = result[(unsigned __int8)v65 + 256] ^ result[HIBYTE(v65)] ^ result[BYTE1(v65) + 512] ^ result[BYTE2(v65) + 768];
  LODWORD(v10) = (v67 + v66 + result[1056]) ^ __ROR4__(v59, 1);
  v68 = v10;
  HIDWORD(v10) = v10;
  v69 = v10 >> 1;
  v70 = (v66 + 2 * v67 + result[1057]) ^ __ROR4__(v61, 31);
  v71 = result[BYTE1(v69) + 256] ^ result[(unsigned __int8)v69] ^ result[BYTE2(v69) + 512] ^ result[HIBYTE(v69) + 768];
  v72 = result[(unsigned __int8)v70 + 256] ^ result[HIBYTE(v70)] ^ result[BYTE1(v70) + 512] ^ result[BYTE2(v70) + 768];
  LODWORD(v10) = (v72 + result[1058] + v71) ^ __ROR4__(v64, 1);
  v73 = v10;
  HIDWORD(v10) = v10;
  v74 = v10 >> 1;
  v75 = (v71 + 2 * v72 + result[1059]) ^ __ROR4__(v65, 31);
  v76 = result[BYTE1(v74) + 256] ^ result[(unsigned __int8)v74] ^ result[BYTE2(v74) + 512] ^ result[HIBYTE(v74) + 768];
  v77 = result[(unsigned __int8)v75 + 256] ^ result[HIBYTE(v75)] ^ result[BYTE1(v75) + 512] ^ result[BYTE2(v75) + 768];
  LODWORD(v10) = (v77 + v76 + result[1060]) ^ __ROR4__(v68, 1);
  HIDWORD(v10) = v10;
  v78 = (v76 + 2 * v77 + result[1061]) ^ __ROR4__(v70, 31);
  v79 = result[(unsigned __int8)((unsigned __int16)(v10 >> 1) >> 8) + 256]
      ^ result[(unsigned __int8)(v10 >> 1)]
      ^ result[(unsigned __int8)((unsigned int)(v10 >> 1) >> 16) + 512]
      ^ result[((unsigned int)(v10 >> 1) >> 24) + 768];
  v80 = result[(unsigned __int8)v78 + 256] ^ result[HIBYTE(v78)] ^ result[BYTE1(v78) + 512] ^ result[BYTE2(v78) + 768];
  v81 = (v80 + result[1062] + v79) ^ __ROR4__(v73, 1);
  v82 = v79 + 2 * v80 + result[1063];
  v83 = result[1030];
  v84 = result[1029] ^ v78;
  v85 = result[1031];
  *(_DWORD *)a3 = result[1028] ^ __ROR4__(v10, 1);
  *(_DWORD *)(a3 + 4) = v84;
  LODWORD(v10) = __ROR4__(v81, 1);
  *(_WORD *)(a3 + 8) = v83 ^ v10;
  *(_BYTE *)(a3 + 10) = (v83 ^ (unsigned int)v10) >> 16;
  *(_BYTE *)(a3 + 11) = (v83 ^ (unsigned int)v10) >> 24;
  *(_DWORD *)(a3 + 12) = v82 ^ __ROR4__(v75, 31) ^ v85;
  return result;
}
