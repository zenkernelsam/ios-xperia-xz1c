// _ZSTD_buildBlockEntropyStats @ 0x1004d9990
__int64 __fastcall ZSTD_buildBlockEntropyStats(
        _QWORD *a1,
        _DWORD *__src,
        char *__dst,
        _DWORD *a4,
        __int64 a5,
        char *a6,
        unsigned __int64 a7)
{
  unsigned __int64 v7; // x24
  __int64 v14; // x26
  unsigned __int8 *v15; // x27
  unsigned int v16; // w8
  int v17; // w9
  int v18; // w8
  unsigned __int64 v19; // x28
  int v20; // w24
  _DWORD *v21; // x24
  unsigned __int64 v22; // x26
  unsigned __int64 v23; // x8
  unsigned __int64 v24; // x0
  unsigned __int64 v25; // x27
  __int64 v26; // x8
  __int64 v27; // d0
  int v28; // w9
  __int64 v29; // x10
  _BOOL4 v31; // w8
  unsigned int v32; // w0
  unsigned __int64 v33; // x28
  unsigned __int64 v34; // x0
  bool v35; // [xsp+10h] [xbp-80h]
  int v36; // [xsp+14h] [xbp-7Ch]
  _BOOL4 v37; // [xsp+14h] [xbp-7Ch]
  __int64 v38; // [xsp+18h] [xbp-78h] BYREF
  int v39; // [xsp+20h] [xbp-70h]
  unsigned __int64 v40; // [xsp+28h] [xbp-68h]
  __int64 v41; // [xsp+30h] [xbp-60h]

  v7 = a7;
  v15 = (unsigned __int8 *)a1[2];
  v14 = a1[3];
  v16 = a4[7];
  v17 = a4[18];
  if ( v17 == 1 )
    goto LABEL_9;
  if ( v17 == 2 )
  {
    LODWORD(v38) = 255;
    goto LABEL_4;
  }
  if ( v16 != 1 )
  {
LABEL_9:
    v19 = a7;
    LODWORD(v38) = 255;
    v21 = __src + 514;
    v35 = v16 > 7;
    v36 = __src[514];
    memcpy(__dst, __src, 0x810u);
  }
  else
  {
    v19 = a7;
    v20 = a4[6];
    LODWORD(v38) = 255;
    v35 = 0;
    v36 = __src[514];
    memcpy(__dst, __src, 0x810u);
    if ( v20 )
    {
LABEL_16:
      v18 = 0;
      v7 = v19;
      goto LABEL_17;
    }
    v21 = __src + 514;
  }
  v22 = v14 - (_QWORD)v15;
  v23 = 63;
  if ( *v21 == 2 )
    v23 = 6;
  if ( v23 >= v22 )
    goto LABEL_16;
  v7 = v19;
  v24 = HIST_count_wksp(a6, (unsigned int *)&v38, v15, v22, a6, v19);
  v25 = v24;
  if ( v24 > 0xFFFFFFFFFFFFFF88LL )
    goto LABEL_38;
  if ( v24 == v22 )
  {
    v18 = 1;
    goto LABEL_17;
  }
  if ( v24 <= (v22 >> 7) + 4 )
  {
LABEL_5:
    v18 = 0;
LABEL_17:
    *(_DWORD *)a5 = v18;
    *(_QWORD *)(a5 + 136) = 0;
    goto LABEL_18;
  }
  v31 = v36;
  if ( v36 == 1 )
    v31 = HUF_validateCTable((__int64)__src, (int *)a6, v38);
  v37 = v31;
  bzero(__dst, 0x808u);
  v32 = HUF_optimalTableLog(11, v22, v38, (__int64)(a6 + 1024), v19 - 1024, (__int64)__dst, (unsigned int *)a6, 2 * v35);
  v25 = HUF_buildCTable_wksp((__int64)__dst, (unsigned int *)a6, v38, v32, (__int64)(a6 + 1024), v19 - 1024);
  if ( v25 > 0xFFFFFFFFFFFFFF88LL )
  {
LABEL_38:
    *(_QWORD *)(a5 + 136) = v25;
    return v25;
  }
  v33 = HUF_estimateCompressedSize((__int64)__dst, (unsigned int *)a6, v38);
  v25 = HUF_writeCTable_wksp((_BYTE *)(a5 + 4), 0x80u, (__int64)__dst, v38, v25, (__int64)(a6 + 1024), v7 - 1024);
  if ( v37 )
  {
    v34 = HUF_estimateCompressedSize((__int64)__src, (unsigned int *)a6, v38);
    if ( v34 < v22 && (v25 + 12 >= v22 || v34 <= v25 + v33) )
    {
      memcpy(__dst, __src, 0x810u);
      v18 = 3;
      goto LABEL_17;
    }
  }
  if ( v25 + v33 >= v22 )
  {
LABEL_4:
    memcpy(__dst, __src, 0x810u);
    goto LABEL_5;
  }
  *(_DWORD *)a5 = 2;
  *((_DWORD *)__dst + 514) = 1;
  *(_QWORD *)(a5 + 136) = v25;
  if ( v25 > 0xFFFFFFFFFFFFFF88LL )
    return v25;
LABEL_18:
  v26 = a1[1] - *a1;
  if ( v26 )
  {
    sub_1004DC894(
      &v38,
      a1,
      v26 >> 3,
      __src + 516,
      __dst + 2064,
      a5 + 156,
      a5 + 289,
      (unsigned int)a4[7],
      a6,
      a6 + 212,
      v7 - 212);
    v26 = v40;
    if ( v40 > 0xFFFFFFFFFFFFFF88LL )
      goto LABEL_23;
    v27 = v38;
    v28 = v39;
    v29 = v41;
  }
  else
  {
    v28 = 0;
    v29 = 0;
    *((_DWORD *)__dst + 1401) = 0;
    v27 = 0;
    *((_QWORD *)__dst + 701) = 0;
  }
  *(_QWORD *)(a5 + 144) = v27;
  *(_DWORD *)(a5 + 152) = v28;
  *(_QWORD *)(a5 + 304) = v29;
LABEL_23:
  *(_QWORD *)(a5 + 296) = v26;
  if ( (unsigned __int64)v26 >= 0xFFFFFFFFFFFFFF89LL )
    return v26;
  else
    return 0;
}
