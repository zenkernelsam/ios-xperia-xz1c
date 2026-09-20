// _ipaddr_ntoa @ 0x10043d854
__int64 __fastcall ipaddr_ntoa(__int64 result)
{
  if ( result )
  {
    if ( *(_BYTE *)(result + 20) == 6 )
      return ip6addr_ntoa();
    else
      return ip4addr_ntoa();
  }
  return result;
}
