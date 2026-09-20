// _nghttp3_read_varint @ 0x10046cb00
size_t __fastcall nghttp3_read_varint(unsigned __int64 *a1, unsigned __int8 *__src, unsigned __int8 *a3, int a4)
{
  unsigned __int64 v8; // x8
  size_t v9; // x19
  unsigned __int64 v10; // x8
  unsigned __int64 uvarintlen; // x0
  unsigned __int64 v12; // x8
  size_t v13; // x23

  if ( __src == a3 )
    sub_100527308();
  v8 = a1[1];
  if ( !v8 )
  {
    if ( *a1 )
      sub_1005272E0();
    uvarintlen = nghttp3_get_uvarintlen(__src);
    v9 = uvarintlen;
    v12 = a3 - __src;
    if ( uvarintlen >= a3 - __src )
      v13 = a3 - __src;
    else
      v13 = uvarintlen;
    if ( v12 >= uvarintlen )
    {
      nghttp3_get_uvarint(a1, __src);
      return v9;
    }
    if ( !a4 )
    {
      memcpy((char *)a1 - uvarintlen + 8, __src, v13);
      ((_BYTE *)a1 - v9)[8] &= 0x3Fu;
      a1[1] = v9 - v13;
      return v13;
    }
    return -101;
  }
  if ( v8 >= a3 - __src )
    v9 = a3 - __src;
  else
    v9 = a1[1];
  memcpy((char *)a1 - v8 + 8, __src, v9);
  v10 = a1[1] - v9;
  a1[1] = v10;
  if ( v10 )
  {
    if ( !a4 )
      return v9;
    return -101;
  }
  *a1 = bswap64(*a1);
  return v9;
}
