// _ipaddr_aton @ 0x10043d870
__int64 __fastcall ipaddr_aton(__int64 result, __int64 a2)
{
  _BYTE *i; // x8
  int v3; // w9

  if ( result )
  {
    for ( i = (_BYTE *)result; ; ++i )
    {
      v3 = (unsigned __int8)*i;
      if ( !*i || v3 == 46 )
        break;
      if ( v3 == 58 )
      {
        if ( a2 )
          *(_BYTE *)(a2 + 20) = 6;
        return ip6addr_aton();
      }
    }
    if ( a2 )
      *(_BYTE *)(a2 + 20) = 0;
    return ip4addr_aton();
  }
  return result;
}
