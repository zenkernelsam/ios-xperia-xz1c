// _tailscale_client_recv_udp6 @ 0x1003a5760
__int64 __fastcall tailscale_client_recv_udp6(
        __int64 a1,
        __int128 *a2,
        __int64 a3,
        unsigned __int8 *a4,
        unsigned __int64 a5)
{
  __int64 result; // x0
  uint64_t *v9; // x24
  int v12; // w0
  __int64 v13; // x0
  unsigned __int8 *v14; // x2
  __int64 v15; // x3
  _DWORD *v16; // x1
  _OWORD *v17; // x1
  uint64_t v18; // x0
  __int64 v19; // [xsp+0h] [xbp-C0h] BYREF
  unsigned __int8 *v20; // [xsp+8h] [xbp-B8h] BYREF
  _DWORD v21[11]; // [xsp+10h] [xbp-B0h] BYREF
  _DWORD v22[2]; // [xsp+3Ch] [xbp-84h] BYREF
  __int128 v23; // [xsp+44h] [xbp-7Ch]
  __int64 v24; // [xsp+54h] [xbp-6Ch]
  __int64 v25; // [xsp+5Ch] [xbp-64h]
  int v26; // [xsp+64h] [xbp-5Ch]
  _OWORD v27[2]; // [xsp+68h] [xbp-58h] BYREF

  result = 4294967294LL;
  if ( a1 && a4 && a5 )
  {
    v9 = (uint64_t *)(a1 + 542856);
    if ( (*(_BYTE *)(a1 + 542871) & 1) != 0 )
      return 0;
    *(_BYTE *)(a1 + 542867) = 1;
    v24 = 0;
    v25 = 0;
    v26 = 0;
    v22[1] = 2;
    v23 = *a2;
    LOWORD(v24) = a3;
    v12 = magicsock_classify_packet(a4, a5);
    v22[0] = v12;
    if ( v12 == 2 )
    {
      if ( (sub_1003A54B8(a1, a4, a5) & 1) != 0 )
        return 0;
    }
    else
    {
      if ( v12 == 4 )
      {
        v19 = 0;
        v20 = 0;
        if ( (unsigned int)magicsock_unwrap_peer_relay(
                             *(_QWORD *)a1,
                             (__int64)v22,
                             (__int64)a4,
                             a5,
                             (__int64)v21,
                             &v20,
                             (unsigned __int64 *)&v19,
                             v27) )
        {
          if ( v21[0] == 1 )
          {
            if ( (unsigned int)sub_1003A51A8(a1, v27, v20, v19) )
            {
              v18 = wireguard_sys_now_ns();
              if ( !*v9 || v18 - *v9 >= 0xA7A358201LL )
                *(_BYTE *)(a1 + 538606) = 1;
              *v9 = v18;
            }
            return 0;
          }
          if ( v21[0] == 3 )
          {
            v13 = *(_QWORD *)a1;
            v15 = v19;
            v14 = v20;
            v16 = v21;
LABEL_21:
            magicsock_recv_packet(v13, v16, (__int64)v14, v15);
          }
        }
        return 0;
      }
      if ( (v12 & 0xFFFFFFFE) != 2 && v12 == 1 )
      {
        v17 = (unsigned int)magicsock_find_peer_by_udp6(*(_QWORD *)a1, (__int64)a2, a3, (__int64)v27) ? v27 : 0LL;
        if ( (unsigned int)sub_1003A51A8(a1, v17, a4, a5) )
        {
          sub_1003A5458(a1);
          return 0;
        }
      }
    }
    v13 = *(_QWORD *)a1;
    v16 = v22;
    v14 = a4;
    v15 = a5;
    goto LABEL_21;
  }
  return result;
}
