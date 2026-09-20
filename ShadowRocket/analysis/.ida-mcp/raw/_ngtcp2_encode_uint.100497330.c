// _ngtcp2_encode_uint @ 0x100497330
_BYTE *__fastcall ngtcp2_encode_uint(_WORD *a1, unsigned __int64 a2)
{
  _BYTE *result; // x0
  unsigned __int64 v3; // x8
  _BYTE *v4; // x8
  unsigned __int64 v5; // x12

  if ( a2 > 9 )
  {
    if ( a2 > 0x63 )
    {
      v3 = (19 * (unsigned __int64)((unsigned int)__clz(a2 | 1) ^ 0x3F)) >> 6;
      if ( qword_10066FCB0[v3] < a2 )
        ++v3;
      v4 = (char *)a1 + v3;
      result = v4 + 1;
      do
      {
        v5 = a2;
        a2 /= 0x64u;
        *(_WORD *)(v4 - 1) = *(_WORD *)&a00010203040506[2 * (v5 - 100 * a2)];
        v4 -= 2;
      }
      while ( v5 >> 4 > 0x270 );
      if ( v5 > 0x3E7 )
        *(_WORD *)(v4 - 1) = *(_WORD *)&a00010203040506[2 * a2];
      else
        *v4 = a2 | 0x30;
    }
    else
    {
      *a1 = *(_WORD *)&a00010203040506[2 * a2];
      return a1 + 1;
    }
  }
  else
  {
    *(_BYTE *)a1 = a2 | 0x30;
    return (char *)a1 + 1;
  }
  return result;
}
