// _ZSTD_loadCEntropy @ 0x1004da610
__int64 __fastcall ZSTD_loadCEntropy(__int64 a1, _WORD *a2, __int64 a3, __int64 a4)
{
  __int64 v8; // x23
  unsigned __int64 CTable; // x0
  unsigned __int64 v10; // x24
  __int64 v11; // x22
  unsigned __int64 v12; // x0
  unsigned __int64 v13; // x23
  unsigned __int64 v14; // x0
  _DWORD *v15; // x3
  unsigned __int64 v16; // x23
  unsigned __int64 v17; // x0
  unsigned __int64 v18; // x22
  int v19; // w8
  __int64 v20; // x8
  _DWORD *v21; // x22
  unsigned __int64 v22; // x0
  unsigned __int64 v23; // x23
  int v24; // w8
  __int64 v25; // x8
  _DWORD *v26; // x10
  unsigned __int64 v27; // x8
  unsigned int v29; // w11
  int v30; // w12
  unsigned int v31; // w11
  unsigned __int16 *v32; // x12
  __int64 v34; // x11
  unsigned __int64 v35; // x12
  unsigned int v37; // [xsp+0h] [xbp-100h] BYREF
  unsigned int v38; // [xsp+4h] [xbp-FCh] BYREF
  unsigned int v39; // [xsp+8h] [xbp-F8h] BYREF
  int v40[27]; // [xsp+Ch] [xbp-F4h] BYREF
  unsigned __int16 v41[32]; // [xsp+78h] [xbp-88h] BYREF

  v8 = a3 + 8;
  *(_DWORD *)(a1 + 2056) = 1;
  v39 = 31;
  v40[0] = 255;
  *(_DWORD *)v41 = 1;
  CTable = HUF_readCTable(a1, v40, a3 + 8, a4 - 8, v41);
  if ( !*(_DWORD *)v41 && v40[0] == 255 )
    *(_DWORD *)(a1 + 2056) = 2;
  if ( CTable <= 0xFFFFFFFFFFFFFF88LL )
  {
    v10 = a3 + a4;
    v11 = v8 + CTable;
    v12 = FSE_readNCount(v41, &v39, v40, (_DWORD *)(v8 + CTable), v10 - (v8 + CTable));
    if ( v12 <= 0xFFFFFFFFFFFFFF88LL && v40[0] < 9u )
    {
      v13 = v12;
      v14 = FSE_buildCTable_wksp((_WORD *)(a1 + 2064), v41, 31, v40[0], a2, 0x2200u);
      v15 = (_DWORD *)(v11 + v13);
      v16 = v14 >= 0xFFFFFFFFFFFFFF89LL ? v11 : v11 + v13;
      if ( v14 <= 0xFFFFFFFFFFFFFF88LL )
      {
        v38 = 52;
        v17 = FSE_readNCount(v40, &v38, &v37, v15, v10 - (_QWORD)v15);
        if ( v17 <= 0xFFFFFFFFFFFFFF88LL && v37 <= 9 )
        {
          v18 = v17;
          if ( (unsigned __int64)FSE_buildCTable_wksp(
                                   (_WORD *)(a1 + 2836),
                                   (unsigned __int16 *)v40,
                                   v38,
                                   v37,
                                   a2,
                                   0x2200u) <= 0xFFFFFFFFFFFFFF88LL )
          {
            if ( v38 >= 0x34 )
            {
              v20 = 0;
              while ( *(_WORD *)((char *)v40 + v20) )
              {
                v20 += 2;
                if ( (_DWORD)v20 == 106 )
                {
                  v19 = 2;
                  goto LABEL_20;
                }
              }
            }
            v19 = 1;
LABEL_20:
            *(_DWORD *)(a1 + 5608) = v19;
            v21 = (_DWORD *)(v16 + v18);
            v38 = 35;
            v22 = FSE_readNCount(v40, &v38, &v37, v21, v10 - (_QWORD)v21);
            if ( v22 <= 0xFFFFFFFFFFFFFF88LL && v37 <= 9 )
            {
              v23 = v22;
              if ( (unsigned __int64)FSE_buildCTable_wksp(
                                       (_WORD *)(a1 + 4288),
                                       (unsigned __int16 *)v40,
                                       v38,
                                       v37,
                                       a2,
                                       0x2200u) <= 0xFFFFFFFFFFFFFF88LL )
              {
                if ( v38 >= 0x23 )
                {
                  v25 = 0;
                  while ( *(_WORD *)((char *)v40 + v25) )
                  {
                    v25 += 2;
                    if ( (_DWORD)v25 == 72 )
                    {
                      v24 = 2;
                      goto LABEL_29;
                    }
                  }
                }
                v24 = 1;
LABEL_29:
                *(_DWORD *)(a1 + 5612) = v24;
                v26 = (_DWORD *)((char *)v21 + v23);
                v27 = (unsigned __int64)v21 + v23 + 12;
                if ( v27 <= v10 )
                {
                  *(_DWORD *)(a1 + 5616) = *v26;
                  *(_DWORD *)(a1 + 5620) = v26[1];
                  *(_DWORD *)(a1 + 5624) = v26[2];
                  v29 = __clz(v10 - v27 + 0x20000) ^ 0x1F;
                  if ( v10 - v27 >= 0xFFFE0000 )
                    v29 = 31;
                  if ( v39 >= v29 )
                  {
                    v31 = v29 + 1;
                    v32 = v41;
                    while ( *v32++ )
                    {
                      if ( !--v31 )
                      {
                        v30 = 2;
                        goto LABEL_39;
                      }
                    }
                  }
                  v30 = 1;
LABEL_39:
                  v34 = 0;
                  *(_DWORD *)(a1 + 5604) = v30;
                  while ( 1 )
                  {
                    v35 = *(unsigned int *)(a1 + 5616 + v34);
                    if ( !(_DWORD)v35 || v10 - v27 < v35 )
                      break;
                    v34 += 4;
                    if ( v34 == 12 )
                      return v27 - a3;
                  }
                }
              }
            }
          }
        }
      }
    }
  }
  return -30;
}
