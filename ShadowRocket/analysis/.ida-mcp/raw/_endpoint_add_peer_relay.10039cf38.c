// _endpoint_add_peer_relay @ 0x10039cf38
__int64 __fastcall endpoint_add_peer_relay(
        __int64 a1,
        __int64 a2,
        int a3,
        int a4,
        int a5,
        unsigned int a6,
        __int128 *a7,
        __int64 a8)
{
  __int64 v8; // x8
  __int64 v9; // x8
  __int64 v10; // x10
  __int64 v11; // x12
  __int64 v12; // x12
  __int64 v13; // x13
  __int64 v15; // x12
  bool v16; // zf
  bool v17; // zf
  _BYTE *v19; // x10
  __int64 v20; // x11
  __int128 v21; // q0

  v8 = 0;
  if ( a8 && !HIBYTE(a6) && a3 && a1 && a2 && a7 )
  {
    v9 = *(unsigned int *)(a1 + 3944);
    if ( (int)v9 < 1 )
    {
LABEL_33:
      *(_DWORD *)(a1 + 3944) = v9 + 1;
      v8 = a1 + 120LL * (int)v9 + 104;
LABEL_35:
      *(_QWORD *)(v8 + 112) = 0;
      *(_OWORD *)(v8 + 80) = 0u;
      *(_OWORD *)(v8 + 96) = 0u;
      *(_OWORD *)(v8 + 48) = 0u;
      *(_OWORD *)(v8 + 64) = 0u;
      *(_OWORD *)(v8 + 16) = 0u;
      *(_OWORD *)(v8 + 32) = 0u;
      *(_OWORD *)v8 = 0u;
      *(_DWORD *)v8 = 4;
      *(_OWORD *)(v8 + 8) = *(_OWORD *)a2;
      *(_WORD *)(v8 + 24) = a3;
      *(_DWORD *)(v8 + 28) = a4;
      *(_DWORD *)(v8 + 32) = a6;
      v21 = *a7;
      *(_OWORD *)(v8 + 52) = a7[1];
      *(_OWORD *)(v8 + 36) = v21;
      *(_BYTE *)(v8 + 68) = a5;
      *(_QWORD *)(v8 + 72) = a8;
      *(_BYTE *)(v8 + 112) = 1;
      *(_DWORD *)(a1 + 3948) = -1;
    }
    else
    {
      v10 = 0;
      do
      {
        v11 = a1 + v10;
        if ( *(_DWORD *)(a1 + v10 + 104) == 4
          && *(unsigned __int8 *)(v11 + 172) == a5
          && *(unsigned __int16 *)(a1 + v10 + 128) == a3
          && *(_DWORD *)(a1 + v10 + 136) == a6 )
        {
          v13 = *(_QWORD *)(v11 + 112);
          v12 = *(_QWORD *)(v11 + 120);
          if ( v13 == *(_QWORD *)a2 && v12 == *(_QWORD *)(a2 + 8) )
          {
            v15 = a1 + v10;
            v16 = *(_QWORD *)(a1 + v10 + 140) == *(_QWORD *)a7 && *(_QWORD *)(a1 + v10 + 148) == *((_QWORD *)a7 + 1);
            v17 = v16 && *(_QWORD *)(a1 + v10 + 156) == *((_QWORD *)a7 + 2);
            if ( v17 && *(_QWORD *)(a1 + v10 + 164) == *((_QWORD *)a7 + 3) )
            {
              *(_BYTE *)(v15 + 216) = 1;
              *(_DWORD *)(v15 + 132) = a4;
              *(_QWORD *)(v15 + 176) = a8;
              return v15 + 104;
            }
          }
        }
        v10 += 120;
      }
      while ( 120 * v9 != v10 );
      v19 = (_BYTE *)(a1 + 216);
      v20 = *(unsigned int *)(a1 + 3944);
      do
      {
        if ( (*v19 & 1) == 0 )
        {
          v8 = (__int64)(v19 - 112);
          goto LABEL_35;
        }
        v19 += 120;
        --v20;
      }
      while ( v20 );
      if ( (int)v9 <= 31 )
        goto LABEL_33;
      return 0;
    }
  }
  return v8;
}
