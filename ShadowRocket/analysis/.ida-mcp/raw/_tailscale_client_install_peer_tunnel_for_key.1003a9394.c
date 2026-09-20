// _tailscale_client_install_peer_tunnel_for_key @ 0x1003a9394 size=0xb4
__int64 __fastcall tailscale_client_install_peer_tunnel_for_key(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 result; // x0
  __int64 peer_by_key; // x22
  _BYTE v9[2024]; // [xsp+0h] [xbp-820h] BYREF

  result = 0;
  if ( a1 && a2 )
  {
    peer_by_key = control_find_peer_by_key(*(_QWORD *)(a1 + 8));
    result = sub_1003A8D58(a1, peer_by_key, 1, a3, a4, v9);
    if ( (_DWORD)result )
      return sub_1003A924C(a1, peer_by_key, v9, 0);
  }
  return result;
}