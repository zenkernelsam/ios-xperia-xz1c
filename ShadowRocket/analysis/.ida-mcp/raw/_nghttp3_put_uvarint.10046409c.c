// _nghttp3_put_uvarint @ 0x10046409c
__int64 __fastcall nghttp3_put_uvarint(_BYTE *a1, unsigned __int64 a2)
{
  __int64 result; // x0
  __int16 v4; // [xsp+2h] [xbp-1Eh] BYREF
  unsigned int v5; // [xsp+4h] [xbp-1Ch] BYREF
  unsigned __int64 v6; // [xsp+8h] [xbp-18h] BYREF

  if ( a2 > 0x3F )
  {
    if ( a2 >> 14 )
    {
      if ( a2 >> 30 )
      {
        if ( a2 >> 62 )
          sub_100526610();
        v6 = bswap64(a2);
        result = nghttp3_cpymem(a1, &v6, 8);
        LOBYTE(a2) = *a1 | 0xC0;
      }
      else
      {
        v5 = bswap32(a2);
        result = nghttp3_cpymem(a1, &v5, 4);
        LOBYTE(a2) = *a1 | 0x80;
      }
    }
    else
    {
      v4 = bswap32(a2) >> 16;
      result = nghttp3_cpymem(a1, &v4, 2);
      LOBYTE(a2) = *a1 | 0x40;
    }
  }
  else
  {
    result = (__int64)(a1 + 1);
  }
  *a1 = a2;
  return result;
}
