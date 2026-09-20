// _tailscale_client_recv_udp4 @ 0x1003a4fb8
__int64 __fastcall tailscale_client_recv_udp4(
        __int64 a1,
        int *a2,
        __int64 a3,
        unsigned __int8 *a4,
        unsigned __int64 a5)
{
  __int64 result; // x0
  uint64_t *v9; // x24
  int v12; // w9
  int v13; // w0
  __int64 v14; // x0
  unsigned __int8 *v15; // x2
  __int64 v16; // x3
  _DWORD *v17; // x1
  _OWORD *v18; // x1
  uint64_t v19; // x0
  __int64 v20; // [xsp+0h] [xbp-C0h] BYREF
  unsigned __int8 *v21; // [xsp+8h] [xbp-B8h] BYREF
  _DWORD v22[11]; // [xsp+10h] [xbp-B0h] BYREF
  _DWORD v23[3]; // [xsp+3Ch] [xbp-84h] BYREF
  __int128 v24; // [xsp+48h] [xbp-78h]
  __int128 v25; // [xsp+58h] [xbp-68h]
  _OWORD v26[2]; // [xsp+68h] [xbp-58h] BYREF

  result = 4294967294LL;
  if ( a1 && a4 && a5 )
  {
    v9 = (uint64_t *)(a1 + 542856);
    if ( (*(_BYTE *)(a1 + 542871) & 1) != 0 )
      return 0;
    v24 = 0u;
    v25 = 0u;
    v12 = *a2;
    v23[1] = 1;
    v23[2] = v12;
    LOWORD(v24) = a3;
    v13 = magicsock_classify_packet(a4, a5);
    v23[0] = v13;
    if ( v13 == 2 )
    {
      if ( (sub_1003A54B8(a1, a4, a5) & 1) != 0 )
        return 0;
    }
    else
    {
      if ( v13 == 4 )
      {
        v20 = 0;
        v21 = 0;
        if ( (unsigned int)magicsock_unwrap_peer_relay(
                             *(_QWORD *)a1,
                             (__int64)v23,
                             (__int64)a4,
                             a5,
                             (__int64)v22,
                             &v21,
                             (unsigned __int64 *)&v20,
                             v26) )
        {
          if ( v22[0] == 1 )
          {
            if ( (unsigned int)sub_1003A51A8(a1, v26, v21, v20) )
            {
              v19 = wireguard_sys_now_ns();
              if ( !*v9 || v19 - *v9 >= 0xA7A358201LL )
                *(_BYTE *)(a1 + 538606) = 1;
              *v9 = v19;
            }
            return 0;
          }
          if ( v22[0] == 3 )
          {
            v14 = *(_QWORD *)a1;
            v16 = v20;
            v15 = v21;
            v17 = v22;
LABEL_21:
            magicsock_recv_packet(v14, v17, (__int64)v15, v16);
          }
        }
        return 0;
      }
      if ( (v13 & 0xFFFFFFFE) != 2 && v13 == 1 )
      {
        v18 = (unsigned int)magicsock_find_peer_by_udp4(*(_QWORD *)a1, (__int64)a2, a3, (__int64)v26) ? v26 : 0LL;
        if ( (unsigned int)sub_1003A51A8(a1, v18, a4, a5) )
        {
          sub_1003A5458(a1);
          return 0;
        }
      }
    }
    v14 = *(_QWORD *)a1;
    v17 = v23;
    v15 = a4;
    v16 = a5;
    goto LABEL_21;
  }
  return result;
}
