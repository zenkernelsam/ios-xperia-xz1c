// _ZSTD_ldm_blockCompress @ 0x100515a4c
__int64 __fastcall ZSTD_ldm_blockCompress(
        __int64 *a1,
        __int64 a2,
        __int64 a3,
        _QWORD *a4,
        int a5,
        unsigned __int64 a6,
        __int64 a7)
{
  int v13; // w2
  __int64 v14; // x8
  __int64 (__fastcall *v15)(); // x0
  __int64 v16; // x19
  unsigned __int64 v18; // x26
  unsigned __int64 v19; // x8
  unsigned int v21; // w8
  int v22; // w9
  unsigned int v23; // w9
  unsigned __int64 v24; // x27
  unsigned int v25; // w9
  __int64 v26; // x10
  __int64 v27; // x28
  __int64 v28; // x25
  unsigned int v29; // w23
  int v30; // w8
  unsigned int v31; // w8
  int v32; // w9
  unsigned int v33; // w9
  __int64 v34; // x0
  unsigned __int64 v35; // x8
  char *v36; // x9
  _OWORD *v37; // x10
  _OWORD *v38; // x11
  _OWORD *v39; // x9
  __int128 *v40; // x10
  __int128 v41; // t1
  unsigned __int64 v42; // x11
  char v43; // t1
  __int64 v44; // x10
  unsigned __int64 v45; // x9
  _OWORD *v46; // x10
  __int128 *v47; // x11
  __int128 v48; // t1
  __int64 v49; // x9
  unsigned __int64 v50; // x10
  unsigned __int64 v51; // x12
  unsigned int v52; // [xsp+4h] [xbp-5Ch]
  __int64 (__fastcall *v53)(); // [xsp+8h] [xbp-58h]

  if ( *(_DWORD *)(a2 + 28) >= *(_DWORD *)(a2 + 24) )
  {
    v14 = *(_QWORD *)(a2 + 248);
    if ( v14 )
    {
      if ( *(_DWORD *)(v14 + 140) )
        v13 = 3;
      else
        v13 = 2;
    }
    else
    {
      v13 = 0;
    }
  }
  else
  {
    v13 = 1;
  }
  v52 = *(_DWORD *)(a2 + 272);
  v15 = ZSTD_selectBlockCompressor(*(_DWORD *)(a2 + 280), a5, v13);
  if ( *(_DWORD *)(a2 + 280) > 6u )
  {
    *(_QWORD *)(a2 + 288) = a1;
    v16 = ((__int64 (__fastcall *)(__int64, __int64, _QWORD *, unsigned __int64, __int64))v15)(a2, a3, a4, a6, a7);
    ZSTD_ldm_skipRawSeqStoreBytes((__int64)a1, a7);
    return v16;
  }
  v53 = v15;
  v18 = a6 + a7;
  v19 = a1[1];
  if ( v19 < a1[3] && a7 >= 1 )
  {
    v24 = v18 - 32;
    while ( 1 )
    {
      v25 = v18 - a6;
      v26 = *a1 + 12 * v19;
      v27 = *(_QWORD *)v26;
      v28 = HIDWORD(*(_QWORD *)v26);
      v29 = *(_DWORD *)(v26 + 8);
      if ( v29 + (unsigned int)v28 <= (int)v18 - (int)a6 )
      {
        a1[1] = v19 + 1;
        if ( !(_DWORD)v27 )
          goto LABEL_15;
      }
      else
      {
        if ( v25 - (unsigned int)v28 >= v52 )
          v30 = *(_QWORD *)v26;
        else
          v30 = 0;
        if ( v25 <= (unsigned int)v28 )
        {
          LODWORD(v27) = 0;
        }
        else
        {
          v29 = v25 - v28;
          LODWORD(v27) = v30;
        }
        ZSTD_ldm_skipSequences(a1, v25, v52);
        if ( !(_DWORD)v27 )
          goto LABEL_15;
      }
      v31 = a6 - *(_DWORD *)(a2 + 8);
      v32 = *(_DWORD *)(a2 + 44);
      if ( v32 + 1024 < v31 )
      {
        v33 = v31 - v32 - 1024;
        if ( v33 >= 0x200 )
          v33 = 512;
        *(_DWORD *)(a2 + 44) = v31 - v33;
      }
      sub_100515E08(a2, a6);
      v34 = ((__int64 (__fastcall *)(__int64, __int64, _QWORD *, unsigned __int64, __int64))v53)(a2, a3, a4, a6, v28);
      *(_QWORD *)((char *)a4 + 4) = *a4;
      v35 = a6 + v28;
      *(_DWORD *)a4 = v27;
      v36 = (char *)(a6 + v28 - v34);
      v37 = *(_OWORD **)(a3 + 24);
      if ( a6 + v28 > v24 )
        break;
      *v37 = *(_OWORD *)v36;
      v44 = *(_QWORD *)(a3 + 24);
      if ( (unsigned __int64)v34 > 0x10 )
      {
        *(_OWORD *)(v44 + 16) = *((_OWORD *)v36 + 1);
        if ( v34 >= 33 )
        {
          v45 = v44 + v34;
          v46 = (_OWORD *)(v44 + 32);
          v47 = (__int128 *)(a6 + v28 - v34 + 48);
          do
          {
            *v46 = *(v47 - 1);
            v48 = *v47;
            v47 += 2;
            v46[1] = v48;
            v46 += 2;
          }
          while ( (unsigned __int64)v46 < v45 );
        }
        goto LABEL_48;
      }
      *(_QWORD *)(a3 + 24) = v44 + v34;
      v49 = *(_QWORD *)(a3 + 8);
LABEL_51:
      *(_WORD *)(v49 + 4) = v34;
      *(_DWORD *)v49 = v27 + 3;
      if ( (unsigned __int64)v29 - 3 >= 0x10000 )
      {
        v51 = (unsigned __int64)(v49 - *(_QWORD *)a3) >> 3;
        *(_DWORD *)(a3 + 72) = 2;
        *(_DWORD *)(a3 + 76) = v51;
      }
      *(_WORD *)(v49 + 6) = v29 - 3;
      *(_QWORD *)(a3 + 8) = v49 + 8;
      a6 = v35 + v29;
      v19 = a1[1];
      if ( v19 >= a1[3] || a6 >= v18 )
        goto LABEL_15;
    }
    if ( (unsigned __int64)v36 <= v24 )
    {
      v38 = (_OWORD *)((char *)v37 + v24 - (_QWORD)v36);
      *v37 = *(_OWORD *)v36;
      if ( (__int64)(v24 - (_QWORD)v36) >= 17 )
      {
        v39 = v37 + 1;
        v40 = (__int128 *)(a6 + v28 - v34 + 32);
        do
        {
          *v39 = *(v40 - 1);
          v41 = *v40;
          v40 += 2;
          v39[1] = v41;
          v39 += 2;
        }
        while ( v39 < v38 );
      }
      v36 = (char *)(v18 - 32);
      v37 = v38;
    }
    if ( (unsigned __int64)v36 < v35 )
    {
      v42 = v35 - (_QWORD)v36;
      do
      {
        v43 = *v36++;
        *(_BYTE *)v37 = v43;
        v37 = (_OWORD *)((char *)v37 + 1);
        --v42;
      }
      while ( v42 );
    }
LABEL_48:
    *(_QWORD *)(a3 + 24) += v34;
    v49 = *(_QWORD *)(a3 + 8);
    if ( (unsigned __int64)v34 >= 0x10000 )
    {
      v50 = (unsigned __int64)(v49 - *(_QWORD *)a3) >> 3;
      *(_DWORD *)(a3 + 72) = 1;
      *(_DWORD *)(a3 + 76) = v50;
    }
    goto LABEL_51;
  }
LABEL_15:
  v21 = a6 - *(_DWORD *)(a2 + 8);
  v22 = *(_DWORD *)(a2 + 44);
  if ( v22 + 1024 < v21 )
  {
    v23 = v21 - v22 - 1024;
    if ( v23 >= 0x200 )
      v23 = 512;
    *(_DWORD *)(a2 + 44) = v21 - v23;
  }
  sub_100515E08(a2, a6);
  return ((__int64 (__fastcall *)(__int64, __int64, _QWORD *, unsigned __int64, unsigned __int64))v53)(
           a2,
           a3,
           a4,
           a6,
           v18 - a6);
}
