// _ngtcp2_buf_trunc @ 0x10047167c
__int64 __fastcall ngtcp2_buf_trunc(__int64 result, unsigned __int64 a2)
{
  __int64 v2; // x8

  v2 = *(_QWORD *)(result + 16);
  if ( *(_QWORD *)(result + 24) - v2 > a2 )
    *(_QWORD *)(result + 24) = v2 + a2;
  return result;
}
