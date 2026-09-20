// _ngtcp2_fmt_write_int64 @ 0x1004876e4
__int64 __fastcall ngtcp2_fmt_write_int64(_BYTE *a1, __int64 a2)
{
  if ( a2 < 0 )
  {
    *a1++ = 45;
    a2 = -a2;
  }
  return ngtcp2_encode_uint(a1, a2);
}
