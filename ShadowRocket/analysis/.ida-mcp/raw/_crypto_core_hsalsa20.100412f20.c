// _crypto_core_hsalsa20 @ 0x100412f20
__int64 __fastcall crypto_core_hsalsa20(
        int *a1,
        int *a2,
        int *a3,
        int *a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9)
{
  int v9; // w8
  int v10; // w9
  int v11; // w10
  int v12; // w11
  int v13; // w13
  int v14; // w14
  int v15; // w4
  int v16; // w12
  int v17; // w3
  int v18; // w6
  int v19; // w2
  int v20; // w5
  int v21; // w16
  int v22; // w17
  unsigned int v23; // w15
  int v24; // w1
  int v25; // w7
  int v26; // w4
  int v27; // w7
  int v28; // w6
  int v29; // w8
  int v30; // w1
  int v31; // w5
  int v32; // w14
  int v33; // w9
  int v34; // w2
  int v35; // w13
  int v36; // w17
  int v37; // w10
  int v38; // w12
  int v39; // w16
  int v40; // w3
  int v41; // w11

  if ( a4 )
  {
    v9 = *a4;
    v10 = a4[1];
    v11 = a4[2];
    v12 = a4[3];
  }
  else
  {
    v12 = 1797285236;
    v11 = 2036477234;
    v10 = 857760878;
    v9 = 1634760805;
  }
  v14 = *a3;
  v13 = a3[1];
  v16 = a3[2];
  v15 = a3[3];
  v17 = a3[4];
  v18 = a3[5];
  v20 = a3[6];
  v19 = a3[7];
  v22 = *a2;
  v21 = a2[1];
  v23 = 22;
  v25 = a2[2];
  v24 = a2[3];
  do
  {
    v26 = v15 ^ __ROR4__(v18 + v9, 25);
    v27 = v25 ^ __ROR4__(v26 + v9, 23);
    v28 = v18 ^ __ROR4__(v27 + v26, 19);
    v29 = v9 ^ __ROR4__(v28 + v27, 14);
    v30 = v24 ^ __ROR4__(v10 + v14, 25);
    v31 = v20 ^ __ROR4__(v30 + v10, 23);
    v32 = v14 ^ __ROR4__(v31 + v30, 19);
    v33 = v10 ^ __ROR4__(v32 + v31, 14);
    v34 = v19 ^ __ROR4__(v11 + v22, 25);
    v35 = v13 ^ __ROR4__(v34 + v11, 23);
    v36 = v22 ^ __ROR4__(v35 + v34, 19);
    v37 = v11 ^ __ROR4__(v36 + v35, 14);
    v38 = v16 ^ __ROR4__(v12 + v17, 25);
    v39 = v21 ^ __ROR4__(v38 + v12, 23);
    v40 = v17 ^ __ROR4__(v39 + v38, 19);
    v41 = v12 ^ __ROR4__(v40 + v39, 14);
    v14 = v32 ^ __ROR4__(v29 + v38, 25);
    v13 = v35 ^ __ROR4__(v14 + v29, 23);
    v16 = v38 ^ __ROR4__(v13 + v14, 19);
    v9 = v29 ^ __ROR4__(v16 + v13, 14);
    v22 = v36 ^ __ROR4__(v33 + v26, 25);
    v21 = v39 ^ __ROR4__(v22 + v33, 23);
    v15 = v26 ^ __ROR4__(v21 + v22, 19);
    v10 = v33 ^ __ROR4__(v15 + v21, 14);
    v17 = v40 ^ __ROR4__(v37 + v30, 25);
    v25 = v27 ^ __ROR4__(v17 + v37, 23);
    v24 = v30 ^ __ROR4__(v25 + v17, 19);
    v11 = v37 ^ __ROR4__(v24 + v25, 14);
    v18 = v28 ^ __ROR4__(v41 + v34, 25);
    v20 = v31 ^ __ROR4__(v18 + v41, 23);
    v19 = v34 ^ __ROR4__(v20 + v18, 19);
    v23 -= 2;
    v12 = v41 ^ __ROR4__(v19 + v20, 14);
  }
  while ( v23 > 2 );
  *a1 = v9;
  a1[1] = v10;
  a1[2] = v11;
  a1[3] = v12;
  a1[4] = v22;
  a1[5] = v21;
  a1[6] = v25;
  a1[7] = v24;
  return 0;
}
