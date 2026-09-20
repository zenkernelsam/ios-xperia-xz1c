// _magicsock_refresh_peer_rtt @ 0x10039e92c
__int64 __fastcall magicsock_refresh_peer_rtt(__int64 *a1, _QWORD *a2)
{
  int v2; // w22
  __int64 peer; // x0
  __int64 v5; // x20
  __int64 (__fastcall *v6)(__int64); // x9
  uint64_t v7; // x0
  uint64_t v8; // x21
  __int64 best; // x0
  int v10; // w8
  __int64 v11; // x23
  _BYTE *v12; // x24
  _DWORD *v13; // x2

  LOBYTE(v2) = 0;
  if ( a1 && a2 )
  {
    peer = endpoint_get_peer(a1[32978], a2);
    if ( !peer )
      goto LABEL_20;
    v5 = peer;
    v6 = (__int64 (__fastcall *)(__int64))a1[73269];
    if ( v6 )
      v7 = v6(a1[73262]);
    else
      v7 = wireguard_sys_now_ns();
    v8 = v7;
    best = endpoint_get_best(v5);
    if ( best
      && *(_DWORD *)best != 3
      && v8 - *(_QWORD *)(best + 80) > 0x77359400
      && (magicsock_send_disco_ping(a1, v5 + 32, best, 0) & 1) != 0 )
    {
      LOBYTE(v2) = 1;
      return v2 & 1;
    }
    v10 = *(_DWORD *)(v5 + 3944);
    if ( v10 < 1 )
    {
LABEL_20:
      LOBYTE(v2) = 0;
      return v2 & 1;
    }
    v11 = 0;
    v2 = 0;
    v12 = (_BYTE *)(v5 + 216);
    do
    {
      v13 = v12 - 112;
      if ( *v12 == 1 && *v13 != 3 && v8 - *((_QWORD *)v12 - 4) >= 0x77359401 )
      {
        v2 |= magicsock_send_disco_ping(a1, v5 + 32, v13, 0);
        v10 = *(_DWORD *)(v5 + 3944);
      }
      ++v11;
      v12 += 120;
    }
    while ( v11 < v10 );
  }
  return v2 & 1;
}
