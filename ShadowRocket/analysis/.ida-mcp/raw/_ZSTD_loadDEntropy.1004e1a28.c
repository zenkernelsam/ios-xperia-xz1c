// _ZSTD_loadDEntropy @ 0x1004e1a28
__int64 __fastcall ZSTD_loadDEntropy(__int64 a1, __int64 a2, unsigned __int64 a3)
{
  __int64 v6; // x23
  unsigned __int64 DTableX2_wksp; // x0
  unsigned __int64 v8; // x21
  unsigned __int64 v9; // x26
  _DWORD *v10; // x23
  unsigned __int64 v11; // x0
  unsigned __int64 v12; // x22
  char *v13; // x24
  unsigned __int64 v14; // x0
  unsigned __int64 v15; // x23
  char *v16; // x25
  unsigned __int64 v17; // x0
  unsigned __int64 v18; // x24
  unsigned __int64 v19; // x9
  __int64 v21; // x8
  unsigned __int64 v22; // x9
  __int64 v23; // x11
  unsigned __int64 v24; // x13
  unsigned int v26; // [xsp+4h] [xbp-CCh] BYREF
  unsigned int v27; // [xsp+8h] [xbp-C8h] BYREF
  _BYTE v28[106]; // [xsp+Eh] [xbp-C2h] BYREF

  if ( a3 >= 9 )
  {
    v6 = a2 + 8;
    DTableX2_wksp = HUF_readDTableX2_wksp((_DWORD *)(a1 + 10264), (char *)(a2 + 8), a3 - 8, (_OWORD *)a1, 0x2818u);
    if ( DTableX2_wksp <= 0xFFFFFFFFFFFFFF88LL )
    {
      v8 = DTableX2_wksp;
      v9 = a2 + a3;
      v10 = (_DWORD *)(v6 + DTableX2_wksp);
      v27 = 31;
      v11 = FSE_readNCount(v28, &v27, &v26, v10, a2 + a3 - (_QWORD)v10);
      if ( v11 <= 0xFFFFFFFFFFFFFF88LL && v27 <= 0x1F && v26 < 9 )
      {
        v12 = v11;
        ZSTD_buildFSETable(a1 + 4104, v28);
        v13 = (char *)v10 + v12;
        v27 = 52;
        v14 = FSE_readNCount(v28, &v27, &v26, (_DWORD *)((char *)v10 + v12), v9 - ((_QWORD)v10 + v12));
        if ( v14 <= 0xFFFFFFFFFFFFFF88LL && v27 <= 0x34 && v26 < 0xA )
        {
          v15 = v14;
          ZSTD_buildFSETable(a1 + 6160, v28);
          v16 = &v13[v15];
          v27 = 35;
          v17 = FSE_readNCount(v28, &v27, &v26, &v13[v15], v9 - (_QWORD)&v13[v15]);
          if ( v17 <= 0xFFFFFFFFFFFFFF88LL && v27 <= 0x23 && v26 < 0xA )
          {
            v18 = v17;
            ZSTD_buildFSETable(a1, v28);
            v19 = (unsigned __int64)&v16[v18 + 12];
            if ( v19 <= v9 )
            {
              v21 = 0;
              v22 = v9 - v19;
              v23 = -8LL - (v8 + v12 + v15 + v18);
              while ( 1 )
              {
                v24 = *(unsigned int *)(v8 + v12 + v18 + v15 + a2 + 8 + 4 * v21);
                if ( !(_DWORD)v24 || v22 < v24 )
                  break;
                *(_DWORD *)(a1 + 26652 + 4 * v21++) = v24;
                v23 -= 4;
                if ( v21 == 3 )
                  return -v23;
              }
            }
          }
        }
      }
    }
  }
  return -30;
}
