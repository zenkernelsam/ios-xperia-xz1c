// _tailscale_client_netcheck_working_udp @ 0x1003a78e0
__int64 __fastcall tailscale_client_netcheck_working_udp(__int64 result)
{
  if ( result )
  {
    if ( (*(_BYTE *)(result + 542871) & 1) != 0 )
      return 0;
    else
      return *(unsigned __int8 *)(result + 542864);
  }
  return result;
}
