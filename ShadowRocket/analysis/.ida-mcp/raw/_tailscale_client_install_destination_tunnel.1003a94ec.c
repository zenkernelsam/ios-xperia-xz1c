// _tailscale_client_install_destination_tunnel @ 0x1003a94ec size=0xb4
__int64 __fastcall tailscale_client_install_destination_tunnel(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5)
{
  __int64 result; // x0
  __int64 peer_for_destination; // x22
  _BYTE v10[2024]; // [xsp+0h] [xbp-820h] BYREF

  result = 0;
  if ( a1 && a2 )
  {
    peer_for_destination = tailscale_client_find_peer_for_destination(a1, a2, a3);
    result = sub_1003A8D58(a1, peer_for_destination, 1, a4, a5, v10);
    if ( (_DWORD)result )
      return sub_1003A924C(a1, peer_for_destination, v10, 1);
  }
  return result;
}