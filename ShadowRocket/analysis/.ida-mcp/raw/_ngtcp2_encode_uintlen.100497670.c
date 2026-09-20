// _ngtcp2_encode_uintlen @ 0x100497670
unsigned __int64 __fastcall ngtcp2_encode_uintlen(unsigned __int64 a1)
{
  unsigned __int64 v1; // x8

  v1 = (19 * (unsigned __int64)((unsigned int)__clz(a1 | 1) ^ 0x3F)) >> 6;
  if ( qword_10066FCB0[v1] < a1 )
    ++v1;
  return v1 + 1;
}
