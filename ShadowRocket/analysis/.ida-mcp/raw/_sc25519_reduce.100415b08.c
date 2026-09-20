// _sc25519_reduce @ 0x100415b08
unsigned __int16 *__fastcall sc25519_reduce(unsigned __int16 *result)
{
  unsigned __int64 v1; // x9
  unsigned __int64 v2; // x20
  unsigned __int64 v3; // x21
  unsigned __int64 v4; // x25
  unsigned __int64 v5; // x26
  unsigned __int64 v6; // x24
  unsigned __int64 v7; // x22
  __int64 v8; // x17
  unsigned __int64 v9; // x28
  unsigned __int64 v10; // x27
  unsigned __int64 v11; // x2
  unsigned __int64 v12; // x3
  unsigned __int64 v13; // x4
  unsigned __int64 v14; // x19
  unsigned __int64 v15; // x6
  unsigned __int64 v16; // x24
  __int64 v17; // x20
  __int64 v18; // x21
  unsigned __int64 v19; // x5
  unsigned __int64 v20; // x19
  unsigned __int64 v21; // x4
  unsigned __int64 v22; // x6
  unsigned __int64 v23; // x24
  __int64 v24; // x20
  __int64 v25; // x19
  __int64 v26; // x25
  __int64 v27; // x26
  __int64 v28; // x22
  unsigned __int64 v29; // x4
  __int64 v30; // x19
  unsigned __int64 v31; // x3
  unsigned __int64 v32; // x6
  unsigned __int64 v33; // x20
  unsigned __int64 v34; // x22
  unsigned __int64 v35; // x5
  unsigned __int64 v36; // x19
  unsigned __int64 v37; // x24
  unsigned __int64 v38; // x25
  unsigned __int64 v39; // x16
  unsigned __int64 v40; // x1
  __int64 v41; // x7
  __int64 v42; // x23
  unsigned __int64 v43; // x19
  unsigned __int64 v44; // x12
  unsigned __int64 v45; // x21
  unsigned __int64 v46; // x16
  unsigned __int64 v47; // x1
  unsigned __int64 v48; // x7
  unsigned __int64 v49; // x20
  unsigned __int64 v50; // x7
  unsigned __int64 v51; // x23
  unsigned __int64 v52; // x8
  __int64 v53; // x25
  __int64 v54; // x21
  __int64 v55; // x11
  __int64 v56; // x16
  unsigned __int64 v57; // x6
  unsigned __int64 v58; // x12
  unsigned __int64 v59; // x20
  unsigned __int64 v60; // x1
  unsigned __int64 v61; // x2
  unsigned __int64 v62; // x8
  __int64 v63; // x5
  unsigned __int64 v64; // x3
  unsigned __int64 v65; // x19
  unsigned __int64 v66; // x4
  unsigned __int64 v67; // x20
  __int64 v68; // x2
  __int64 v69; // x21
  unsigned __int64 v70; // x7
  __int64 v71; // x16
  unsigned __int64 v72; // x11
  __int64 v73; // x21
  __int64 v74; // x12
  signed __int64 v75; // x6
  signed __int64 v76; // x5
  __int64 v77; // x7
  __int64 v78; // x23
  signed __int64 v79; // x24
  __int64 v80; // x2
  __int64 v81; // x1
  __int64 v82; // x16
  __int64 v83; // x11
  __int64 v84; // x12
  signed __int64 v85; // x8
  __int64 v86; // x13
  __int64 v87; // x14
  __int64 v88; // x13
  __int64 v89; // x14
  __int64 v90; // x10
  __int64 v91; // x9
  __int64 v92; // x10
  __int64 v93; // x9
  __int64 v94; // x10
  __int64 v95; // x9
  __int64 v96; // x11
  unsigned __int64 v97; // x10

  v1 = *(unsigned int *)((char *)result + 15);
  v2 = *((unsigned int *)result + 9);
  v3 = (v2 >> 24)
     | ((unsigned __int64)*((unsigned __int8 *)result + 40) << 8)
     | ((unsigned __int64)*((unsigned __int8 *)result + 41) << 16);
  v4 = ((unsigned __int64)(HIBYTE(*((_DWORD *)result + 11))
                         | (*((unsigned __int8 *)result + 48) << 8)
                         | (*((unsigned __int8 *)result + 49) << 16)) >> 2)
     & 0x1FFFFF;
  v5 = ((unsigned __int64)*(unsigned int *)((char *)result + 49) >> 7) & 0x1FFFFF;
  v6 = ((unsigned __int64)*((unsigned int *)result + 13) >> 4) & 0x1FFFFF;
  v7 = ((unsigned __int64)(HIBYTE(*((_DWORD *)result + 13))
                         | (*((unsigned __int8 *)result + 56) << 8)
                         | (*((unsigned __int8 *)result + 57) << 16)) >> 1)
     & 0x1FFFFF;
  v8 = ((v1 >> 6) & 0x1FFFFF) + 666643LL * (unsigned int)v4;
  v9 = (*(unsigned __int16 *)((char *)result + 21) | ((unsigned __int64)(*((_BYTE *)result + 23) & 0x1F) << 16))
     + 470296LL * (unsigned int)v5
     + 666643LL * (unsigned int)v6
     + 654183LL * (unsigned int)v4;
  v10 = (((v1 >> 24)
        | ((unsigned __int64)*((unsigned __int8 *)result + 19) << 8)
        | ((unsigned __int64)*((unsigned __int8 *)result + 20) << 16)) >> 3)
      + 666643LL * (unsigned int)v5
      + 470296LL * (unsigned int)v4
      + ((unsigned __int64)(v8 + 0x100000) >> 21);
  v11 = (((unsigned __int64)*(unsigned int *)((char *)result + 23) >> 5) & 0x1FFFFF)
      + 654183LL * (unsigned int)v5
      + 470296LL * (unsigned int)v6
      - 997805LL * (int)v4
      + 666643LL * (unsigned int)v7
      + ((v9 + 0x100000) >> 21);
  v12 = (((unsigned __int64)(HIBYTE(*(_DWORD *)((char *)result + 23))
                           | (*((unsigned __int8 *)result + 27) << 8)
                           | (*((unsigned __int8 *)result + 28) << 16)) >> 2)
       & 0x1FFFFF)
      - 997805LL * (int)v5
      + 654183LL * (unsigned int)v6
      + 136657LL * (unsigned int)v4;
  v13 = (((unsigned __int64)*((unsigned int *)result + 7) >> 7) & 0x1FFFFF)
      + 136657LL * (unsigned int)v5
      - 997805LL * (int)v6
      - 683901LL * (int)v4;
  v14 = (((unsigned __int64)*(unsigned int *)((char *)result + 31) >> 4) & 0x1FFFFF)
      - 683901LL * (int)v5
      + 136657LL * (unsigned int)v6;
  v15 = (((unsigned __int64)(HIBYTE(*(_DWORD *)((char *)result + 31))
                           | (*((unsigned __int8 *)result + 35) << 8)
                           | (*((unsigned __int8 *)result + 36) << 16)) >> 1)
       & 0x1FFFFF)
      - 683901LL * (int)v6;
  v16 = (unsigned __int64)*((unsigned int *)result + 15) >> 3;
  v17 = ((v2 >> 6) & 0x1FFFFF) - 997805LL * (int)v16;
  v18 = (v3 >> 3) + 136657LL * (unsigned int)v16;
  v19 = (result[21] | ((unsigned __int64)(result[22] & 0x1F) << 16)) - 683901LL * (int)v16;
  v20 = v14 + 470296LL * (unsigned int)v16;
  v21 = v13 + 666643LL * (unsigned int)v16;
  v22 = v15 + 654183LL * (unsigned int)v16;
  v23 = ((unsigned __int64)*(unsigned int *)((char *)result + 57) >> 6) & 0x1FFFFF;
  v24 = v17 + 136657LL * (unsigned int)v23 - 683901LL * (int)v7;
  v25 = v20 + 654183LL * (unsigned int)v23 - 997805LL * (int)v7;
  v26 = v12 + 666643LL * (unsigned int)v23 + 470296LL * (unsigned int)v7;
  v27 = v21 + 470296LL * (unsigned int)v23 + 654183LL * (unsigned int)v7 + ((v26 + 0x100000) >> 21);
  v28 = v22 - 997805LL * (int)v23 + 136657LL * (unsigned int)v7 + ((v25 + 0x100000) >> 21);
  v29 = v25 - ((v25 + 0x100000) & 0xFFFFFFFFFFE00000LL);
  v30 = v18 - 683901LL * (int)v23 + ((v24 + 0x100000) >> 21);
  v31 = (((unsigned __int64)*((unsigned int *)result + 11) >> 5) & 0x1FFFFF) + ((__int64)(v19 + 0x100000) >> 21);
  v32 = v29 + ((v27 + 0x100000) >> 21);
  v33 = v24 - ((v24 + 0x100000) & 0xFFFFFFFFFFE00000LL) + ((v28 + 0x100000) >> 21);
  v34 = v28 - ((v28 + 0x100000) & 0xFFFFFFFFFFE00000LL);
  v35 = v19 - ((v19 + 0x100000) & 0xFFFFFFFFFFE00000LL) + ((v30 + 0x100000) >> 21);
  v36 = v30 - ((v30 + 0x100000) & 0xFFFFFFFFFFE00000LL);
  v37 = v26 - 683901 * v31 - ((v26 + 0x100000) & 0xFFFFFFFFFFE00000LL);
  v38 = (((unsigned __int64)*(unsigned int *)((char *)result + 7) >> 7) & 0x1FFFFF) + 666643 * v36;
  v39 = (((unsigned __int64)*(unsigned int *)(result + 5) >> 4) & 0x1FFFFF) + 666643 * v35 + 470296 * v36;
  v40 = (((unsigned __int64)(HIBYTE(*(_DWORD *)(result + 5))
                           | (*((unsigned __int8 *)result + 14) << 8)
                           | (*((unsigned __int8 *)result + 15) << 16)) >> 1)
       & 0x1FFFFF)
      + 666643 * v31
      + 470296 * v35
      + 654183 * v36;
  v41 = v8 - ((v8 + 0x100000) & 0x7FFFFE00000LL) + 470296 * v31 + 654183 * v35 - 997805 * v36;
  v42 = v10 - ((v10 + 0x100000) & 0x7FFFFFFFFFE00000LL) + 654183 * v31 - 997805 * v35 + 136657 * v36;
  v43 = v9 - ((v9 + 0x100000) & 0xFFFFFE00000LL) + ((v10 + 0x100000) >> 21) - 997805 * v31 + 136657 * v35 - 683901 * v36;
  v44 = (((unsigned __int64)(HIBYTE(*(_DWORD *)(result + 1))
                           | (*((unsigned __int8 *)result + 6) << 8)
                           | (*((unsigned __int8 *)result + 7) << 16)) >> 2)
       & 0x1FFFFF)
      + 666643 * v33;
  v45 = v38 + 470296 * v33;
  v46 = v39 + 654183 * v33;
  v47 = v40 - 997805 * v33;
  v48 = v41 + 136657 * v33;
  v49 = v42 - 683901 * v33;
  v50 = v48 - 683901 * v34;
  v51 = v37 + ((__int64)(v11 + 0x100000) >> 21);
  v52 = (*result | ((unsigned __int64)(result[1] & 0x1F) << 16)) + 666643 * v32;
  v53 = v44 + 470296 * v34 + 654183 * v32;
  v54 = v45 + 654183 * v34 - 997805 * v32;
  v55 = v46 - 997805 * v34 + 136657 * v32;
  v56 = v47 + 136657 * v34 - 683901 * v32;
  v57 = (((unsigned __int64)*(unsigned int *)(result + 1) >> 5) & 0x1FFFFF)
      + 666643 * v34
      + 470296 * v32
      + ((__int64)(v52 + 0x100000) >> 21);
  v58 = v52 - ((v52 + 0x100000) & 0xFFFFFFFFFFE00000LL);
  v59 = v49 + ((__int64)(v50 + 0x100000) >> 21);
  v60 = v50 - ((v50 + 0x100000) & 0xFFFFFFFFFFE00000LL);
  v61 = v11
      + 136657 * v31
      - ((v11 + 0x100000) & 0xFFFFFFFFFFE00000LL)
      - 683901 * v35
      + ((__int64)(v43 + 0x100000) >> 21);
  v62 = v27 - ((v27 + 0x100000) & 0xFFFFFFFFFFE00000LL) + ((__int64)(v51 + 0x100000) >> 21);
  v63 = v57 + 0x100000;
  v64 = v43 - ((v43 + 0x100000) & 0xFFFFFFFFFFE00000LL) + ((__int64)(v59 + 0x100000) >> 21);
  v65 = v59 - ((v59 + 0x100000) & 0xFFFFFFFFFFE00000LL);
  v66 = v51 - ((v51 + 0x100000) & 0xFFFFFFFFFFE00000LL) + ((__int64)(v61 + 0x100000) >> 21);
  v67 = v61 - ((v61 + 0x100000) & 0xFFFFFFFFFFE00000LL);
  v68 = (__int64)(v62 + 0x100000) >> 21;
  v69 = v54 + ((v53 + 0x100000) >> 21);
  v70 = v69 - 997805 * v68 - ((v69 + 0x100000) & 0xFFFFFFFFFFE00000LL);
  v71 = v56 + ((v55 + 0x100000) >> 21);
  v72 = v55 + 136657 * v68 - ((v55 + 0x100000) & 0xFFFFFFFFFFE00000LL) + ((v69 + 0x100000) >> 21);
  v73 = v58 + 666643 * v68;
  v74 = v71 - 683901 * v68;
  v71 += 0x100000;
  v75 = v57 + 470296 * v68 - ((v57 + 0x100000) & 0xFFFFFFFFFFE00000LL) + (v73 >> 21);
  v76 = v53 + 654183 * v68 - ((v53 + 0x100000) & 0xFFFFFFFFFFE00000LL) + (v63 >> 21) + (v75 >> 21);
  v77 = v70 + (v76 >> 21);
  v78 = v72 + (v77 >> 21);
  v79 = v74 - (v71 & 0xFFFFFFFFFFE00000LL) + (v78 >> 21);
  v80 = v60 + (v71 >> 21) + (v79 >> 21);
  v81 = v65 + (v80 >> 21);
  v82 = v64 + (v81 >> 21);
  v83 = v67 + (v82 >> 21);
  v84 = v66 + (v83 >> 21);
  v85 = v62 - ((v62 + 0x100000) & 0xFFFFFFFFFFE00000LL) + (v84 >> 21);
  v86 = (v73 & 0x1FFFFF) + 666643 * (v85 >> 21);
  *((_BYTE *)result + 1) = (unsigned __int16)(v73 + 11283 * (v85 >> 21)) >> 8;
  v87 = (v75 & 0x1FFFFF) + 470296 * (v85 >> 21) + (v86 >> 21);
  *(_BYTE *)result = v73 + 19 * (v85 >> 21);
  *((_BYTE *)result + 2) = ((unsigned __int64)((v73 & 0x1FFFFF) + 666643 * (unsigned int)(v85 >> 21)) >> 16) & 0x1F
                         | (32 * (v75 + 24 * (v85 >> 21) + (v86 >> 21)));
  *((_BYTE *)result + 3) = (unsigned __int64)v87 >> 3;
  *((_BYTE *)result + 4) = (unsigned __int64)v87 >> 11;
  v88 = (v76 & 0x1FFFFF) + 654183 * (v85 >> 21) + (v87 >> 21);
  *((_BYTE *)result + 5) = ((unsigned int)v87 >> 19) & 3 | (4 * (v76 + 103 * (v85 >> 21) + (v87 >> 21)));
  *((_BYTE *)result + 6) = (unsigned __int64)v88 >> 6;
  v89 = (v77 & 0x1FFFFF) - 997805 * (v85 >> 21) + (v88 >> 21);
  *((_BYTE *)result + 7) = ((unsigned int)v88 >> 14) & 0x7F
                         | (((_BYTE)v77 - -83 * (unsigned __int8)(v85 >> 21) + (unsigned __int8)(v88 >> 21)) << 7);
  *((_BYTE *)result + 8) = (unsigned __int64)v89 >> 1;
  *((_BYTE *)result + 9) = (unsigned __int64)v89 >> 9;
  v90 = (v78 & 0x1FFFFF) + 136657 * (v85 >> 21) + (v89 >> 21);
  *((_BYTE *)result + 10) = ((unsigned int)v89 >> 17) & 0xF | (16 * (v78 - 47 * (v85 >> 21) + (v89 >> 21)));
  *((_BYTE *)result + 11) = (unsigned __int64)v90 >> 4;
  *((_BYTE *)result + 12) = (unsigned __int64)v90 >> 12;
  v91 = (v79 & 0x1FFFFF) - 683901 * (v85 >> 21) + (v90 >> 21);
  *((_BYTE *)result + 13) = ((v90 & 0x100000) != 0) | (2 * (v79 - 125 * (v85 >> 21) + (v90 >> 21)));
  *((_BYTE *)result + 14) = (unsigned __int64)v91 >> 7;
  v92 = (v80 & 0x1FFFFF) + (v91 >> 21);
  *((_BYTE *)result + 15) = ((unsigned int)v91 >> 15) & 0x3F | (((_BYTE)v80 + (unsigned __int8)(v91 >> 21)) << 6);
  *((_BYTE *)result + 16) = (unsigned __int64)v92 >> 2;
  *((_BYTE *)result + 17) = (unsigned __int64)v92 >> 10;
  v93 = (v81 & 0x1FFFFF) + (v92 >> 21);
  *((_BYTE *)result + 18) = ((unsigned int)v92 >> 18) & 7 | (8 * (v81 + (v92 >> 21)));
  *((_BYTE *)result + 19) = (unsigned __int64)v93 >> 5;
  v94 = (v82 & 0x1FFFFF) + (v93 >> 21);
  *((_BYTE *)result + 20) = (unsigned __int64)v93 >> 13;
  *((_BYTE *)result + 22) = (unsigned __int16)(v82 + (v93 >> 21)) >> 8;
  v95 = (v83 & 0x1FFFFF) + (v94 >> 21);
  *((_BYTE *)result + 21) = v94;
  *((_BYTE *)result + 23) = BYTE2(v94) & 0x1F | (32 * (v83 + (v94 >> 21)));
  *((_BYTE *)result + 24) = (unsigned __int64)v95 >> 3;
  *((_BYTE *)result + 25) = (unsigned __int64)v95 >> 11;
  v96 = (v84 & 0x1FFFFF) + (v95 >> 21);
  v97 = (v85 & 0x1FFFFF) + (v96 >> 21);
  *((_BYTE *)result + 26) = ((unsigned int)v95 >> 19) & 3 | (4 * (v84 + (v95 >> 21)));
  *((_BYTE *)result + 27) = (unsigned __int64)v96 >> 6;
  *((_BYTE *)result + 28) = ((unsigned int)v96 >> 14) & 0x7F | (((_BYTE)v85 + (unsigned __int8)(v96 >> 21)) << 7);
  *((_BYTE *)result + 29) = ((unsigned int)(v96 >> 21) + (unsigned int)v85) >> 1;
  *((_BYTE *)result + 30) = v97 >> 9;
  *((_BYTE *)result + 31) = v97 >> 17;
  return result;
}
