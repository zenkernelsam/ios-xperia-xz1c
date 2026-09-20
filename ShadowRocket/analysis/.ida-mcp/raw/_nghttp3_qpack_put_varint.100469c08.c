// _nghttp3_qpack_put_varint @ 0x100469c08
_BYTE *__fastcall nghttp3_qpack_put_varint(_BYTE *a1, unsigned __int64 a2, char a3)
{
  unsigned __int64 v3; // x8
  int v4; // w10
  unsigned __int64 v5; // x9
  _BYTE *v7; // x8
  unsigned __int64 v8; // x10

  v3 = (unsigned int)~(-1 << a3);
  v4 = (unsigned __int8)*a1 & (-1 << a3);
  v5 = a2 - v3;
  if ( a2 >= v3 )
  {
    *a1 = v4 | ~(-1 << a3);
    v7 = a1 + 1;
    if ( v5 >= 0x80 )
    {
      do
      {
        *v7++ = v5 | 0x80;
        v8 = v5 >> 14;
        v5 >>= 7;
      }
      while ( v8 );
      a1 = v7 - 1;
    }
    *v7 = v5;
    return a1 + 2;
  }
  else
  {
    *a1 = v4 | a2;
    return a1 + 1;
  }
}
