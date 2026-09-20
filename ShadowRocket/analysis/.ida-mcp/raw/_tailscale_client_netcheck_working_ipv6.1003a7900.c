// _tailscale_client_netcheck_working_ipv6 @ 0x1003a7900
__int64 __fastcall tailscale_client_netcheck_working_ipv6(__int64 result)
{
  if ( result )
  {
    if ( (*(_BYTE *)(result + 542871) & 1) != 0 )
      return 0;
    else
      return *(unsigned __int8 *)(result + 542866);
  }
  return result;
}
