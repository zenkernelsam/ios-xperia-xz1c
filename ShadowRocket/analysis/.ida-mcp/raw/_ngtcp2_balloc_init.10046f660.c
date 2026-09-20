// _ngtcp2_balloc_init @ 0x10046f660
__int64 __fastcall ngtcp2_balloc_init(_QWORD *a1, __int64 a2, __int64 a3)
{
  if ( (a2 & 0xF) != 0 )
    sub_1005278F8(a1, a2);
  *a1 = a3;
  a1[1] = a2;
  a1[2] = 0;
  return ngtcp2_buf_init(a1 + 3, "", 0);
}
