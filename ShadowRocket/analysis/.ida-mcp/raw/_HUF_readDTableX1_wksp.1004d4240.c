// _HUF_readDTableX1_wksp @ 0x1004d4240
__int64 __fastcall HUF_readDTableX1_wksp(int *a1, char *a2, unsigned __int64 a3, _DWORD *a4, unsigned __int64 a5)
{
  unsigned __int64 v5; // x20
  _BYTE *v8; // x22
  int v9; // w24
  int v10; // w8
  unsigned int v11; // w10
  unsigned int v12; // w25
  int v13; // w8
  __int64 v14; // x23
  unsigned int v15; // w9
  __int64 v16; // x10
  _BYTE *v17; // x11
  __int64 v18; // x12
  char v19; // w14
  _DWORD *v20; // x11
  unsigned int v21; // w12
  int v22; // w11
  _DWORD *v23; // x9
  __int64 v24; // x8
  __int64 v25; // x12
  int *v26; // x13
  int v27; // w14
  unsigned __int64 v28; // x11
  __int64 i; // x13
  __int64 v30; // x16
  __int64 v31; // x17
  __int64 v32; // x12
  __int64 v33; // x13
  int v34; // w9
  _DWORD *v35; // x10
  int v36; // w11
  int *v37; // x12
  int *v38; // x13
  __int64 v39; // x14
  __int64 v40; // x15
  int *v41; // x16
  __int64 v42; // x1
  __int64 v43; // x2
  int v44; // w3
  char v45; // w4
  char *v46; // x5
  __int64 v47; // x6
  _BYTE *v48; // x7
  char v49; // t1
  unsigned __int64 *v50; // x5
  __int64 v51; // x6
  unsigned __int8 *v52; // x7
  unsigned int v53; // t1
  unsigned __int64 v54; // x21
  __int64 v55; // x5
  unsigned __int64 *v56; // x22
  __int64 v57; // x23
  unsigned __int64 v58; // x24
  unsigned __int64 *v59; // x25
  _BYTE *v60; // x5
  __int64 v61; // x6
  char *v62; // x7
  char v63; // t1
  _QWORD *v64; // x5
  __int64 v65; // x6
  unsigned __int8 *v66; // x7
  unsigned int v67; // t1
  __int64 v69; // [xsp+18h] [xbp-48h] BYREF

  v69 = 0;
  if ( a5 < 0x5D4 )
    return -44;
  v8 = a4 + 309;
  v5 = HUF_readStats_wksp(
         (__int64)(a4 + 309),
         0x100u,
         (__int64)a4,
         &v69,
         (_DWORD *)&v69 + 1,
         a2,
         a3,
         (__int64)(a4 + 26),
         876);
  if ( v5 > 0xFFFFFFFFFFFFFF88LL )
    return v5;
  v9 = *a1;
  v10 = (unsigned __int8)*a1;
  v11 = v10 + 1;
  if ( (unsigned int)(v10 + 1) < 0xB )
    v12 = v10 + 1;
  else
    v12 = 11;
  v14 = (unsigned int)v69;
  v13 = HIDWORD(v69);
  v15 = HIDWORD(v69) - v12;
  if ( HIDWORD(v69) <= v12 )
  {
    if ( HIDWORD(v69) < v12 )
    {
      v16 = v12 - HIDWORD(v69);
      if ( (_DWORD)v69 )
      {
        v17 = v8;
        v18 = (unsigned int)v69;
        do
        {
          if ( *v17 )
            v19 = v16;
          else
            v19 = 0;
          *v17++ += v19;
          --v18;
        }
        while ( v18 );
      }
      if ( (unsigned int)v16 < v12 )
      {
        v20 = &a4[v12];
        v21 = v12;
        do
          *v20-- = a4[v15 + v21--];
        while ( (unsigned int)v16 < v21 );
      }
      bzero(&a4[v16 - (v12 + ~v13)], 4LL * (v12 + ~v13) + 4);
    }
    goto LABEL_21;
  }
  v12 = HIDWORD(v69);
  if ( HIDWORD(v69) <= v11 )
  {
LABEL_21:
    v22 = 0;
    *(_BYTE *)a1 = v9;
    *((_BYTE *)a1 + 1) = 0;
    *((_BYTE *)a1 + 2) = v12;
    *((_BYTE *)a1 + 3) = HIBYTE(v9);
    v23 = a4 + 13;
    v24 = v12 + 1;
    v25 = v24;
    v26 = a4;
    do
    {
      v27 = *v26;
      v26[13] = v22;
      v22 += v27;
      ++v26;
      --v25;
    }
    while ( v25 );
    if ( (int)v14 < 4 )
    {
      LODWORD(v28) = 0;
    }
    else
    {
      v28 = 0;
      do
      {
        for ( i = 0; i != 4; ++i )
        {
          v30 = (unsigned __int8)v8[v28 + i];
          v31 = (unsigned int)v23[v30];
          v23[v30] = v31 + 1;
          *((_BYTE *)a4 + v31 + 980) = v28 + i;
        }
        v28 += 4LL;
      }
      while ( v28 < (unsigned int)(v14 - 3) );
    }
    if ( (int)v28 < (int)v14 )
    {
      v28 = (unsigned int)v28;
      do
      {
        v32 = (unsigned __int8)v8[v28];
        v33 = (unsigned int)v23[v32];
        v23[v32] = v33 + 1;
        *((_BYTE *)a4 + v33 + 980) = v28++;
      }
      while ( v14 != v28 );
    }
    v34 = 0;
    v35 = a4 + 245;
    v36 = *a4;
    v37 = a1 + 3;
    v38 = a1 + 1;
    v39 = (__int64)a1 + 7;
    v40 = (__int64)a1 + 5;
    v41 = a1 + 5;
    v42 = 1;
    while ( 1 )
    {
      v43 = (unsigned int)a4[v42];
      v44 = 1 << v42 >> 1;
      v45 = v24 - v42;
      if ( v44 > 3 )
        break;
      if ( v44 == 1 )
      {
        if ( (int)v43 >= 1 )
        {
          v60 = (_BYTE *)(v40 + 2LL * v34);
          v61 = (unsigned int)a4[v42];
          v62 = (char *)v35 + v36;
          do
          {
            v63 = *v62++;
            *(v60 - 1) = v45;
            *v60 = v63;
            v60 += 2;
            --v61;
          }
          while ( v61 );
        }
        goto LABEL_61;
      }
      if ( v44 != 2 )
        goto LABEL_47;
      if ( (int)v43 >= 1 )
      {
        v46 = (char *)v35 + v36;
        v47 = (unsigned int)a4[v42];
        v48 = (_BYTE *)(v39 + 2LL * v34);
        do
        {
          v49 = *v46++;
          *(v48 - 3) = v45;
          *(v48 - 2) = v49;
          *(v48 - 1) = v45;
          *v48 = v49;
          v48 += 4;
          --v47;
        }
        while ( v47 );
      }
LABEL_61:
      v36 += v43;
      v34 += v43 * v44;
      if ( ++v42 == v24 )
        return v5;
    }
    if ( v44 == 4 )
    {
      if ( (int)v43 >= 1 )
      {
        v64 = (_QWORD *)((char *)v38 + 2 * v34);
        v65 = (unsigned int)a4[v42];
        v66 = (unsigned __int8 *)v35 + v36;
        do
        {
          v67 = *v66++;
          *v64++ = 0x1000100010001LL * ((unsigned __int8)(v24 - v42) | ((unsigned __int64)v67 << 8));
          --v65;
        }
        while ( v65 );
      }
      goto LABEL_61;
    }
    if ( v44 == 8 )
    {
      if ( (int)v43 >= 1 )
      {
        v50 = (unsigned __int64 *)((char *)v37 + 2 * v34);
        v51 = (unsigned int)a4[v42];
        v52 = (unsigned __int8 *)v35 + v36;
        do
        {
          v53 = *v52++;
          v54 = 0x1000100010001LL * ((unsigned __int8)(v24 - v42) | ((unsigned __int64)v53 << 8));
          *(v50 - 1) = v54;
          *v50 = v54;
          v50 += 2;
          --v51;
        }
        while ( v51 );
      }
      goto LABEL_61;
    }
LABEL_47:
    if ( (int)v43 >= 1 )
    {
      v55 = 0;
      v56 = (unsigned __int64 *)((char *)v41 + 2 * v34);
      do
      {
        if ( v44 >= 1 )
        {
          v57 = 0;
          v58 = 0x1000100010001LL
              * ((unsigned __int8)(v24 - v42) | ((unsigned __int64)*((unsigned __int8 *)v35 + v55 + v36) << 8));
          v59 = v56;
          do
          {
            *(v59 - 2) = v58;
            *(v59 - 1) = v58;
            *v59 = v58;
            v59[1] = v58;
            v59 += 4;
            v57 += 16;
          }
          while ( v57 < v44 );
        }
        ++v55;
        v56 = (unsigned __int64 *)((char *)v56 + 2 * v44);
      }
      while ( v55 != v43 );
    }
    goto LABEL_61;
  }
  return -44;
}
