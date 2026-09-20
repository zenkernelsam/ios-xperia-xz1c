// _tailscale_client_install_exit_node_tunnel @ 0x1003a9448 size=0xa4
__int64 __fastcall tailscale_client_install_exit_node_tunnel(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v6; // x20
  __int64 result; // x0
  _BYTE v8[2024]; // [xsp+0h] [xbp-820h] BYREF

  v6 = sub_1003A91FC();
  result = sub_1003A8D58(a1, v6, 1, a2, a3, v8);
  if ( (_DWORD)result )
    return sub_1003A924C(a1, v6, v8, 1);
  return result;
}