// _tailscale_client_bind_wg_tunnel @ 0x1003a38ec size=0x18c
__int64 __fastcall tailscale_client_bind_wg_tunnel(__int64 a1, __int64 a2, __int64 a3, int a4)
{
  __int64 v4; // x24
  __int64 v9; // x0
  __int64 v10; // x22
  __int64 v11; // x23
  __int64 v12; // x1
  _QWORD *v13; // x25
  __int64 v14; // x0
  __int128 v15; // q1
  __int128 v16; // q1
  int v18; // w8
  int v19; // w9
  unsigned int v20; // w8

  v4 = 0;
  if ( a1 && a2 && a3 )
  {
    ((void (*)(void))sub_1003A366C)();
    v9 = sub_1003A373C(a1, a2 + 72);
    if ( v9 || (v9 = sub_1003A37C8(a1, (char *)(a2 + 8))) != 0 )
    {
      v10 = v9;
    }
    else
    {
      v18 = *(_DWORD *)(a1 + 535560);
      if ( (unsigned int)v18 >= 0x40 )
        v19 = 64;
      else
        v19 = *(_DWORD *)(a1 + 535560);
      if ( v18 <= 0 )
        v20 = 0;
      else
        v20 = v19;
      if ( v20 > 0x3F )
        return 0;
      v10 = a1 + 120LL * v20 + 527880;
    }
    v11 = a4 & 0xFFFFFF;
    if ( !(_DWORD)v11 || (sub_1003A386C(a1, v11, v10) & 1) != 0 )
      return 0;
    v13 = (_QWORD *)(a1 + 527768);
    v14 = *(_QWORD *)(v10 + 8);
    if ( v14 && v14 != a3 )
    {
      if ( *v13 == v14 )
        *v13 = 0;
      tunnel_free(v14, v12);
    }
    *(_QWORD *)(v10 + 112) = 0;
    *(_OWORD *)(v10 + 80) = 0u;
    *(_OWORD *)(v10 + 96) = 0u;
    *(_OWORD *)(v10 + 64) = 0u;
    *(_OWORD *)(v10 + 16) = 0u;
    *(_OWORD *)(v10 + 32) = 0u;
    *(_OWORD *)v10 = 0u;
    *(_OWORD *)(v10 + 48) = 0u;
    v4 = 1;
    *(_BYTE *)v10 = 1;
    *(_QWORD *)(v10 + 8) = a3;
    *(_DWORD *)(v10 + 112) = v11;
    v15 = *(_OWORD *)(a2 + 88);
    *(_OWORD *)(v10 + 16) = *(_OWORD *)(a2 + 72);
    *(_OWORD *)(v10 + 32) = v15;
    strncpy((char *)(v10 + 48), (const char *)(a2 + 8), 0x3Fu);
    *v13 = a3;
    v16 = *(_OWORD *)(a2 + 88);
    *(_OWORD *)(a1 + 527776) = *(_OWORD *)(a2 + 72);
    *(_OWORD *)(a1 + 527792) = v16;
    *(_BYTE *)(a1 + 527808) = 1;
    strncpy((char *)(a1 + 527809), (const char *)(a2 + 8), 0x3Fu);
    *(_BYTE *)(a1 + 527872) = 0;
    sub_1003A366C(a1);
  }
  return v4;
}