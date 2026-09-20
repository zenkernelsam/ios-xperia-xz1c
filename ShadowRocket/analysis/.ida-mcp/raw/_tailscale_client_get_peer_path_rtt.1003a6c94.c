// _tailscale_client_get_peer_path_rtt @ 0x1003a6c94
__int64 __fastcall tailscale_client_get_peer_path_rtt(__int64 *a1, char *a2, _DWORD *a3, _DWORD *a4)
{
  __int64 peer_by_stable_id; // x0

  if ( a3 )
    *a3 = 0;
  if ( a4 )
    *a4 = 0;
  if ( a1 && a2 && *a2 && (peer_by_stable_id = control_find_peer_by_stable_id(a1[1], a2)) != 0 )
    return magicsock_get_peer_path_rtt(*a1, (_QWORD *)(peer_by_stable_id + 72), a3, a4);
  else
    return 0;
}
