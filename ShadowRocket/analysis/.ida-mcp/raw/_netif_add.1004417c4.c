// _netif_add @ 0x1004417c4
__int64 __fastcall netif_add(
        __int64 a1,
        void *a2,
        void *a3,
        void *a4,
        __int64 a5,
        unsigned int (__fastcall *a6)(__int64),
        __int64 a7)
{
  __int64 result; // x0
  __int64 v12; // x8
  __int64 v13; // x9
  __int64 v14; // x11
  void *v15; // x23
  void *v16; // x24
  void *v17; // x25
  unsigned __int8 v18; // w8
  __int64 *v19; // x11
  char v20; // w8

  result = 0;
  if ( a1 && a6 )
  {
    v12 = 0;
    *(_BYTE *)(a1 + 28) = 0;
    *(_BYTE *)(a1 + 52) = 0;
    *(_BYTE *)(a1 + 76) = 0;
    *(_QWORD *)(a1 + 8) = 0;
    *(_QWORD *)(a1 + 16) = 0;
    *(_BYTE *)(a1 + 24) = 0;
    *(_QWORD *)(a1 + 32) = 0;
    *(_QWORD *)(a1 + 40) = 0;
    *(_BYTE *)(a1 + 48) = 0;
    *(_QWORD *)(a1 + 56) = 0;
    *(_QWORD *)(a1 + 64) = 0;
    *(_QWORD *)(a1 + 168) = sub_100441958;
    v13 = 152;
    *(_BYTE *)(a1 + 72) = 0;
    do
    {
      v14 = a1 + v12;
      *(_QWORD *)(v14 + 80) = 0;
      *(_QWORD *)(v14 + 88) = 0;
      *(_BYTE *)(v14 + 96) = 0;
      *(_BYTE *)(v14 + 100) = 6;
      *(_BYTE *)(a1 + v13++) = 0;
      v12 += 24;
    }
    while ( v12 != 72 );
    if ( a2 )
      v15 = a2;
    else
      v15 = &ip_addr_any;
    if ( a3 )
      v16 = a3;
    else
      v16 = &ip_addr_any;
    *(_QWORD *)(a1 + 184) = sub_100441960;
    if ( a4 )
      v17 = a4;
    else
      v17 = &ip_addr_any;
    *(_WORD *)(a1 + 200) = 0;
    *(_BYTE *)(a1 + 211) = 0;
    nd6_restart_netif(a1);
    *(_QWORD *)(a1 + 192) = a5;
    *(_BYTE *)(a1 + 214) = byte_1008045D6;
    *(_QWORD *)(a1 + 160) = a7;
    netif_set_addr(a1, v15, v16, v17);
    if ( a6(a1) )
    {
      return 0;
    }
    else
    {
      *(_WORD *)(a1 + 202) = *(_WORD *)(a1 + 200);
      v18 = *(_BYTE *)(a1 + 214);
LABEL_17:
      if ( v18 == 0xFF )
      {
        v18 = 0;
        *(_BYTE *)(a1 + 214) = 0;
      }
      v19 = &netif_list;
      while ( 1 )
      {
        v19 = (__int64 *)*v19;
        if ( !v19 )
          break;
        if ( *((unsigned __int8 *)v19 + 214) == v18 )
        {
          *(_BYTE *)(a1 + 214) = ++v18;
          goto LABEL_17;
        }
      }
      if ( v18 == 254 )
        v20 = 0;
      else
        v20 = v18 + 1;
      byte_1008045D6 = v20;
      *(_QWORD *)a1 = netif_list;
      netif_list = a1;
      return a1;
    }
  }
  return result;
}
