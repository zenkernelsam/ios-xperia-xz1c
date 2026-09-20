// _pbuf_get_at @ 0x100442568
__int64 **__fastcall pbuf_get_at(__int64 **result, unsigned __int16 a2)
{
  unsigned int v2; // w8

  if ( result )
  {
    while ( 1 )
    {
      v2 = *((unsigned __int16 *)result + 9);
      if ( v2 > a2 )
        break;
      a2 -= v2;
      result = (__int64 **)*result;
      if ( !result )
        return result;
    }
    return (__int64 **)*((unsigned __int8 *)result[1] + a2);
  }
  return result;
}
