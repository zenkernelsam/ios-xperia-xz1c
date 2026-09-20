// _ssh_chacha_encrypt_bytes @ 0x1003fd820
_DWORD *__fastcall ssh_chacha_encrypt_bytes(
        _DWORD *result,
        __int64 *a2,
        __int64 *a3,
        unsigned __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        __int64 a10,
        __int64 a11,
        __int64 a12,
        __int64 a13,
        __int64 a14,
        __int64 a15,
        __int64 a16,
        __int64 a17,
        __int64 a18)
{
  unsigned __int64 v18; // x27
  int v19; // w24
  int v20; // w13
  int v21; // w25
  int v22; // w7
  int v23; // w30
  __int64 v24; // x9
  __int64 *v25; // x22
  __int64 v26; // x23
  int v27; // w10
  int v28; // w12
  int v29; // w14
  int v30; // w15
  int v31; // w17
  int v32; // w26
  int v33; // w5
  int v34; // w28
  int v35; // w2
  int v36; // w20
  int v37; // w30
  int v38; // w11
  int v39; // w6
  int v40; // w25
  int v41; // w9
  int v42; // w10
  unsigned __int64 v43; // t2
  int v44; // w11
  int v45; // w7
  int v46; // w19
  int v47; // w5
  int v48; // w17
  int v49; // w4
  int v50; // w11
  int v51; // w16
  int v52; // w9
  int v53; // w6
  int v54; // w10
  int v55; // w11
  int v56; // w12
  int v57; // w15
  int v58; // w24
  int v59; // w30
  int v60; // w20
  int v61; // w12
  int v62; // w15
  int v63; // w28
  int v64; // w14
  int v65; // w2
  int v66; // w24
  unsigned int v67; // w25
  int v68; // w14
  int v69; // w2
  int v70; // w27
  int v71; // w8
  int v72; // w21
  int v73; // w11
  int v74; // w2
  int v75; // w12
  int v76; // w7
  int v77; // w11
  int v78; // w16
  int v79; // w7
  int v80; // w15
  int v81; // w9
  int v82; // w16
  int v83; // w8
  int v84; // w9
  int v85; // w16
  int v86; // w17
  int v87; // w8
  int v88; // w9
  int v89; // w4
  int v90; // w7
  int v91; // w16
  int v92; // w28
  int v93; // w26
  int v94; // w23
  int v95; // w19
  int v96; // w4
  int v97; // w17
  int v98; // w5
  int v99; // w15
  int v100; // w6
  int v101; // w21
  int v102; // w14
  int v103; // w12
  int v104; // w10
  int v105; // w20
  int v106; // w11
  int v107; // w2
  unsigned __int64 v108; // x8
  _DWORD *v109; // [xsp+0h] [xbp-E0h]
  __int64 *v110; // [xsp+8h] [xbp-D8h]
  int v111; // [xsp+10h] [xbp-D0h]
  int v112; // [xsp+14h] [xbp-CCh]
  int v113; // [xsp+18h] [xbp-C8h]
  int v114; // [xsp+1Ch] [xbp-C4h]
  int v115; // [xsp+20h] [xbp-C0h]
  int v116; // [xsp+24h] [xbp-BCh]
  int v117; // [xsp+28h] [xbp-B8h]
  int v118; // [xsp+2Ch] [xbp-B4h]
  int v119; // [xsp+30h] [xbp-B0h]
  int v120; // [xsp+34h] [xbp-ACh]
  int v121; // [xsp+38h] [xbp-A8h]
  int v122; // [xsp+3Ch] [xbp-A4h]
  int v123; // [xsp+40h] [xbp-A0h]
  int v124; // [xsp+44h] [xbp-9Ch]
  _BYTE v125[64]; // [xsp+48h] [xbp-98h] BYREF

  if ( a4 )
  {
    v110 = 0;
    v123 = *result;
    v124 = result[1];
    v121 = result[3];
    v122 = result[2];
    v119 = result[5];
    v120 = result[4];
    v18 = (unsigned int)result[7];
    v117 = result[8];
    v118 = result[6];
    v116 = result[9];
    v19 = result[10];
    v115 = result[11];
    v21 = result[12];
    v20 = result[13];
    v23 = result[14];
    v22 = result[15];
    v109 = result;
    v112 = v23;
    v113 = v19;
    v111 = v22;
    while ( 1 )
    {
      if ( a4 > 0x3F )
      {
        v25 = a3;
      }
      else
      {
        v24 = 0;
        do
        {
          v25 = (__int64 *)v125;
          v125[v24] = *((_BYTE *)a2 + v24);
          ++v24;
        }
        while ( a4 != v24 );
        a2 = (__int64 *)v125;
        v110 = a3;
      }
      v26 = -20;
      v27 = v123;
      v28 = v124;
      v29 = v121;
      v30 = v122;
      v32 = v119;
      v31 = v120;
      v33 = v117;
      v34 = v118;
      result = (_DWORD *)v18;
      v35 = v22;
      v36 = v23;
      v37 = v20;
      v114 = v21;
      v38 = v21;
      v40 = v115;
      v39 = v116;
      do
      {
        v41 = v27 + v31;
        v42 = (v27 + v31) ^ v38;
        HIDWORD(v43) = v42;
        LODWORD(v43) = v42;
        v44 = (v43 >> 16) + v33;
        HIDWORD(v43) = v44 ^ v31;
        LODWORD(v43) = v44 ^ v31;
        v45 = (v43 >> 20) + v41;
        LODWORD(v43) = v45 ^ __ROR4__(v42, 16);
        v46 = v43;
        HIDWORD(v43) = v43;
        v47 = (v43 >> 24) + v44;
        LODWORD(v43) = v47 ^ __ROR4__(v44 ^ v31, 20);
        v48 = v43;
        HIDWORD(v43) = v43;
        v49 = v43 >> 25;
        HIDWORD(v43) = (v28 + v32) ^ v37;
        LODWORD(v43) = HIDWORD(v43);
        v50 = (v43 >> 16) + v39;
        HIDWORD(v43) = v50 ^ v32;
        LODWORD(v43) = v50 ^ v32;
        v51 = (v43 >> 20) + v28 + v32;
        LODWORD(v43) = v51 ^ __ROR4__((v28 + v32) ^ v37, 16);
        v52 = v43;
        HIDWORD(v43) = v43;
        v53 = (v43 >> 24) + v50;
        LODWORD(v43) = v53 ^ __ROR4__(v50 ^ v32, 20);
        v54 = v43;
        HIDWORD(v43) = v43;
        v55 = v43 >> 25;
        v56 = v30 + v34;
        v57 = (v30 + v34) ^ v36;
        HIDWORD(v43) = v57;
        LODWORD(v43) = v57;
        v58 = (v43 >> 16) + v19;
        HIDWORD(v43) = v58 ^ v34;
        LODWORD(v43) = v58 ^ v34;
        v59 = (v43 >> 20) + v56;
        LODWORD(v43) = v59 ^ __ROR4__(v57, 16);
        v60 = v43;
        HIDWORD(v43) = v43;
        v61 = (v43 >> 24) + v58;
        LODWORD(v43) = v61 ^ __ROR4__(v58 ^ v34, 20);
        v62 = v43;
        HIDWORD(v43) = v43;
        v63 = v43 >> 25;
        v64 = v29 + v18;
        v65 = v64 ^ v35;
        HIDWORD(v43) = v65;
        LODWORD(v43) = v65;
        v66 = (v43 >> 16) + v40;
        v67 = v66 ^ v18;
        HIDWORD(v43) = v66 ^ v18;
        LODWORD(v43) = v66 ^ v18;
        v68 = (v43 >> 20) + v64;
        LODWORD(v43) = v68 ^ __ROR4__(v65, 16);
        v69 = v43;
        HIDWORD(v43) = v43;
        v70 = (v43 >> 24) + v66;
        LODWORD(v43) = v70 ^ __ROR4__(v67, 20);
        v71 = v43;
        HIDWORD(v43) = v43;
        v72 = v43 >> 25;
        v73 = v55 + v45;
        LODWORD(v43) = v73 ^ __ROR4__(v69, 24);
        v74 = v43;
        HIDWORD(v43) = v43;
        v75 = (v43 >> 16) + v61;
        LODWORD(v43) = v75 ^ __ROR4__(v54, 25);
        v76 = v43;
        HIDWORD(v43) = v43;
        v27 = (v43 >> 20) + v73;
        LODWORD(v43) = v27 ^ __ROR4__(v74, 16);
        HIDWORD(v43) = v43;
        v35 = v43 >> 24;
        v19 = v35 + v75;
        LODWORD(v43) = (v35 + v75) ^ __ROR4__(v76, 20);
        HIDWORD(v43) = v43;
        v32 = v43 >> 25;
        v77 = v63 + v51;
        v78 = (v63 + v51) ^ __ROR4__(v46, 24);
        HIDWORD(v43) = v78;
        LODWORD(v43) = v78;
        v79 = (v43 >> 16) + v70;
        LODWORD(v43) = v79 ^ __ROR4__(v62, 25);
        v80 = v43;
        HIDWORD(v43) = v43;
        v28 = (v43 >> 20) + v77;
        LODWORD(v43) = v28 ^ __ROR4__(v78, 16);
        HIDWORD(v43) = v43;
        v38 = v43 >> 24;
        v40 = v38 + v79;
        LODWORD(v43) = (v38 + v79) ^ __ROR4__(v80, 20);
        HIDWORD(v43) = v43;
        v34 = v43 >> 25;
        LODWORD(v43) = (v72 + v59) ^ __ROR4__(v52, 24);
        v81 = v43;
        HIDWORD(v43) = v43;
        v82 = (v43 >> 16) + v47;
        LODWORD(v43) = v82 ^ __ROR4__(v71, 25);
        v83 = v43;
        HIDWORD(v43) = v43;
        v30 = (v43 >> 20) + v72 + v59;
        LODWORD(v43) = v30 ^ __ROR4__(v81, 16);
        HIDWORD(v43) = v43;
        v37 = v43 >> 24;
        v33 = v37 + v82;
        LODWORD(v43) = (v37 + v82) ^ __ROR4__(v83, 20);
        HIDWORD(v43) = v43;
        LODWORD(v18) = v43 >> 25;
        LODWORD(v43) = (v49 + v68) ^ __ROR4__(v60, 24);
        v84 = v43;
        HIDWORD(v43) = v43;
        v85 = (v43 >> 16) + v53;
        LODWORD(v43) = v85 ^ __ROR4__(v48, 25);
        v86 = v43;
        HIDWORD(v43) = v43;
        v29 = (v43 >> 20) + v49 + v68;
        LODWORD(v43) = v29 ^ __ROR4__(v84, 16);
        HIDWORD(v43) = v43;
        v36 = v43 >> 24;
        v39 = v36 + v85;
        LODWORD(v43) = (v36 + v85) ^ __ROR4__(v86, 20);
        HIDWORD(v43) = v43;
        v31 = v43 >> 25;
        v26 += 2;
      }
      while ( v26 );
      v87 = *(_DWORD *)a2 ^ (v27 + v123);
      v88 = *((_DWORD *)a2 + 1) ^ (v28 + v124);
      v89 = v32 + v119;
      v90 = v34 + v118;
      v91 = *((_DWORD *)a2 + 2) ^ (v30 + v122);
      v92 = *((_DWORD *)a2 + 3) ^ (v29 + v121);
      v93 = *((_DWORD *)a2 + 4) ^ (v31 + v120);
      v94 = *((_DWORD *)a2 + 5) ^ v89;
      v95 = v19 + v113;
      v19 = v113;
      v96 = *((_DWORD *)a2 + 6) ^ v90;
      v97 = *((_DWORD *)a2 + 7) ^ (v18 + (_DWORD)result);
      v98 = *((_DWORD *)a2 + 8) ^ (v33 + v117);
      v99 = *((_DWORD *)a2 + 9) ^ (v39 + v116);
      v100 = v37 + v20;
      v23 = v112;
      v101 = v36 + v112;
      v102 = *((_DWORD *)a2 + 10) ^ v95;
      v103 = *((_DWORD *)a2 + 11) ^ (v40 + v115);
      v104 = *((_DWORD *)a2 + 12) ^ (v38 + v114);
      v105 = *((_DWORD *)a2 + 13) ^ v100;
      v106 = *((_DWORD *)a2 + 14) ^ v101;
      v22 = v111;
      v107 = *((_DWORD *)a2 + 15) ^ (v35 + v111);
      *(_DWORD *)v25 = v87;
      *((_DWORD *)v25 + 1) = v88;
      *((_DWORD *)v25 + 2) = v91;
      *((_DWORD *)v25 + 3) = v92;
      *((_DWORD *)v25 + 4) = v93;
      *((_DWORD *)v25 + 5) = v94;
      *((_DWORD *)v25 + 6) = v96;
      *((_DWORD *)v25 + 7) = v97;
      *((_DWORD *)v25 + 8) = v98;
      *((_DWORD *)v25 + 9) = v99;
      *((_DWORD *)v25 + 10) = v102;
      *((_DWORD *)v25 + 11) = v103;
      *((_DWORD *)v25 + 12) = v104;
      *((_DWORD *)v25 + 13) = v105;
      *((_DWORD *)v25 + 14) = v106;
      *((_BYTE *)v25 + 61) = BYTE1(v107);
      *((_BYTE *)v25 + 62) = BYTE2(v107);
      v21 = v114 + 1;
      if ( v114 == -1 )
        ++v20;
      *((_BYTE *)v25 + 60) = v107;
      *((_BYTE *)v25 + 63) = HIBYTE(v107);
      if ( a4 <= 0x40 )
        break;
      v18 = (unsigned __int64)result;
      a3 = v25 + 8;
      a2 += 8;
      a4 -= 64LL;
    }
    if ( a4 - 1 <= 0x3E )
    {
      v108 = 0;
      do
      {
        *((_BYTE *)v110 + v108) = *((_BYTE *)v25 + v108);
        ++v108;
      }
      while ( v108 < a4 );
    }
    v109[12] = v21;
    v109[13] = v20;
  }
  return result;
}
