// _tailscale_client_get_netmap @ 0x1003a6c38
__int64 __fastcall tailscale_client_get_netmap(__int64 result)
{
  if ( result )
    return control_get_netmap(*(_QWORD *)(result + 8));
  return result;
}
