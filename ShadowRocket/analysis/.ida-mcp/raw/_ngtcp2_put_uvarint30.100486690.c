// _ngtcp2_put_uvarint30 @ 0x100486690
__int64 __fastcall ngtcp2_put_uvarint30(_BYTE *a1, unsigned int a2)
{
  __int64 result; // x0
  unsigned int v4; // [xsp+Ch] [xbp-14h] BYREF

  if ( a2 >> 30 )
    sub_10052A558();
  v4 = bswap32(a2);
  result = ngtcp2_cpymem(a1, &v4, 4);
  *a1 |= 0x80u;
  return result;
}
