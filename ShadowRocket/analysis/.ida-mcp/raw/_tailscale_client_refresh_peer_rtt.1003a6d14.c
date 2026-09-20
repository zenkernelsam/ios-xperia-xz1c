// _tailscale_client_refresh_peer_rtt @ 0x1003a6d14
__int64 __fastcall tailscale_client_refresh_peer_rtt(__int64 a1, char *a2)
{
  __int64 peer_by_stable_id; // x0

  if ( a1
    && a2
    && *a2
    && (peer_by_stable_id = control_find_peer_by_stable_id(*(_QWORD *)(a1 + 8), a2)) != 0
    && *(_BYTE *)(peer_by_stable_id + 968) == 1 )
  {
    return magicsock_refresh_peer_rtt(*(__int64 **)a1, (_QWORD *)(peer_by_stable_id + 72));
  }
  else
  {
    return 0;
  }
}
