// _ngtcp2_fmt_write_uint64w @ 0x100487734
__int64 __fastcall ngtcp2_fmt_write_uint64w(__int64 a1, __int64 a2, unsigned __int64 a3)
{
  unsigned __int64 v6; // x0

  v6 = ngtcp2_encode_uintlen(a2);
  if ( a3 > v6 )
    a1 = ngtcp2_setmem(a1, 48, a3 - v6);
  return ngtcp2_encode_uint(a1, a2);
}
