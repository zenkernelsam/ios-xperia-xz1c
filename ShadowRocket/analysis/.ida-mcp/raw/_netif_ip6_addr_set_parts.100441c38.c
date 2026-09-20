// _netif_ip6_addr_set_parts @ 0x100441c38
__int64 __fastcall netif_ip6_addr_set_parts(__int64 result, int a2, int a3, unsigned int a4, unsigned int a5, int a6)
{
  __int64 v6; // x19
  __int64 v7; // x19
  int v8; // t1
  bool v9; // zf
  bool v10; // zf
  char v11; // w9
  int v12; // w8
  unsigned __int64 v13; // d0
  int v14; // w8
  char v15; // w9
  int v16; // [xsp+8h] [xbp-28h] BYREF
  unsigned __int64 v17; // [xsp+Ch] [xbp-24h]
  int v18; // [xsp+14h] [xbp-1Ch]
  char v19; // [xsp+18h] [xbp-18h]
  unsigned __int8 v20; // [xsp+1Ch] [xbp-14h]

  v6 = result + 24LL * a2;
  v8 = *(_DWORD *)(v6 + 80);
  v7 = v6 + 80;
  if ( v8 != a3
    || (*(_DWORD *)(v7 + 4) == a4 ? (v9 = *(_DWORD *)(v7 + 8) == a5) : (v9 = 0),
        v9 ? (v10 = *(_DWORD *)(v7 + 12) == a6) : (v10 = 0),
        !v10) )
  {
    v16 = a3;
    v17 = __PAIR64__(a5, a4);
    v18 = a6;
    v20 = 6;
    if ( (a3 & 0xC0FF) == 0x80FE )
      v11 = *(_BYTE *)(result + 214) + 1;
    else
      v11 = 0;
    v19 = v11;
    if ( (*(_BYTE *)(result + a2 + 152) & 0x10) != 0 )
    {
      result = tcp_netif_ip_addr_changed(v7, &v16);
      v12 = v20;
      *(_BYTE *)(v7 + 20) = v20;
      if ( v12 != 6 )
      {
        v14 = 0;
        v15 = 0;
        v13 = 0;
        goto LABEL_17;
      }
    }
    else
    {
      *(_BYTE *)(v7 + 20) = 6;
    }
    v13 = v17;
    v14 = v18;
    v15 = v19;
LABEL_17:
    *(_DWORD *)v7 = v16;
    *(_QWORD *)(v7 + 4) = v13;
    *(_DWORD *)(v7 + 12) = v14;
    *(_BYTE *)(v7 + 16) = v15;
  }
  return result;
}
