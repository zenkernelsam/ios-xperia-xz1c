// _tailscale_client_kick_destination_session @ 0x1003a6e74 size=0x58
__int64 __fastcall tailscale_client_kick_destination_session(__int64 a1, __int64 a2)
{
  __int64 peer_for_destination; // x0
  __int64 v4; // x1

  if ( !a1 )
    return 0;
  if ( !a2 )
    return 0;
  peer_for_destination = control_find_peer_for_destination(*(_QWORD *)(a1 + 8));
  if ( !peer_for_destination )
    return 0;
  v4 = sub_1003A6D74(a1, peer_for_destination);
  return sub_1003A5D8C(a1, v4, 0);
}