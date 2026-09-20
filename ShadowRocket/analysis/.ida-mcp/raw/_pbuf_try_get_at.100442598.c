// _pbuf_try_get_at @ 0x100442598
__int64 __fastcall pbuf_try_get_at(__int64 **a1, unsigned __int16 a2)
{
  unsigned int v2; // w8

  if ( !a1 )
    return 0xFFFFFFFFLL;
  while ( 1 )
  {
    v2 = *((unsigned __int16 *)a1 + 9);
    if ( v2 > a2 )
      break;
    a2 -= v2;
    a1 = (__int64 **)*a1;
    if ( !a1 )
      return 0xFFFFFFFFLL;
  }
  return *((unsigned __int8 *)a1[1] + a2);
}
