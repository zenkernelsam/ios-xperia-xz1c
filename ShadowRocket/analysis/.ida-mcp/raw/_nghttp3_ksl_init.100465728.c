// _nghttp3_ksl_init @ 0x100465728
__int64 __fastcall nghttp3_ksl_init(_QWORD *a1, __int64 a2, __int64 a3, unsigned __int64 a4, __int64 a5)
{
  unsigned __int16 v6; // w8
  __int64 v10; // x23
  __int64 result; // x0

  if ( a4 <= 7 )
    sub_1005266D8();
  v6 = a4 + 7;
  if ( a4 + 7 >= 0x10000 )
    sub_1005266B0();
  v10 = v6 & 0xFFF8;
  result = nghttp3_objalloc_init(a1, (32 * (v6 & 0xFFF8) + 303) & 0xFFFFFFE0, a5);
  a1[8] = 0;
  a1[9] = 0;
  a1[10] = 0;
  a1[11] = a2;
  a1[12] = a3;
  a1[13] = 0;
  a1[14] = a4;
  a1[15] = v10;
  return result;
}
