// _tailscale_client_send_ip @ 0x1003a60a0
__int64 __fastcall tailscale_client_send_ip(__int64 a1, unsigned __int8 *a2, unsigned __int64 a3)
{
  __int64 v3; // x22
  unsigned int v5; // w20
  int v7; // w8
  __int64 v9; // x22
  __int64 v10; // x2
  __int64 v11; // x8
  __int64 peer_for_destination; // x0
  __int64 v13; // x0
  __int64 v14; // x22
  uint64_t *v15; // x23
  uint64_t v16; // x0
  int v17; // w0
  unsigned __int64 v18; // x1
  const char *v20; // x2
  __int64 v21; // x0
  __int64 v22; // x1
  _BYTE v23[65600]; // [xsp+8h] [xbp-10078h] BYREF

  v3 = 4294967294LL;
  if ( a1 )
  {
    if ( a2 )
    {
      v5 = a3;
      if ( a3 )
      {
        v7 = *a2 >> 4;
        if ( v7 == 6 )
        {
          if ( a3 < 0x28 )
            return 4294967292LL;
          v9 = 1;
          v10 = 16;
          v11 = 24;
        }
        else
        {
          if ( v7 != 4 || a3 < 0x14 )
            return 4294967292LL;
          v9 = 0;
          v10 = 4;
          v11 = 16;
        }
        __memcpy_chk(v23, &a2[v11], v10, 16);
        peer_for_destination = control_find_peer_for_destination(*(_QWORD *)(a1 + 8), (__int64)v23, v9);
        if ( peer_for_destination )
        {
          v13 = sub_1003A6D74(a1, peer_for_destination);
          if ( v13 )
          {
            v14 = v13;
            v15 = (uint64_t *)(a1 + 542856);
            v16 = wireguard_sys_now_ns();
            if ( !*(_QWORD *)(a1 + 542856) || v16 - *v15 >= 0xA7A358201LL )
              *(_BYTE *)(a1 + 538606) = 1;
            *v15 = v16;
            v17 = wireguard_write(*(_QWORD *)(v14 + 8), (__int64)a2, v5, (__int64)v23, 65600);
            if ( v17 != 1 || !v18 )
            {
              if ( v17 != 2 )
                return 0;
              v20 = wireguard_strerror(v18);
              v3 = 4294967291LL;
              v21 = a1;
              v22 = 4294967291LL;
LABEL_32:
              sub_1003A5CE4(v21, v22, v20);
              return v3;
            }
            if ( *(_QWORD *)a1 )
            {
              if ( (unsigned int)magicsock_send_packet_with_options(
                                   *(__int64 **)a1,
                                   (unsigned __int8 *)(v14 + 16),
                                   (__int64)v23,
                                   v18,
                                   *(unsigned __int8 *)(a1 + 542871)) )
                return 0;
              else
                return 4294967290LL;
            }
            v20 = "wireguard tunnel is not bound to a peer";
          }
          else
          {
            v20 = "destination peer has no installed wireguard tunnel";
          }
          v3 = 4294967292LL;
          v21 = a1;
          v22 = 4294967292LL;
          goto LABEL_32;
        }
        return 4294967292LL;
      }
    }
  }
  return v3;
}
