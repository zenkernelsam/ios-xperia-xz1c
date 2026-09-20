// _ngtcp2_pkt_append_ping_and_padding @ 0x100490abc
unsigned __int64 __fastcall ngtcp2_pkt_append_ping_and_padding(
        __int64 a1,
        unsigned __int64 a2,
        unsigned __int64 *a3,
        __int64 a4)
{
  unsigned __int64 v4; // x21
  __int64 v5; // x19
  _QWORD *v7; // x22
  unsigned int v8; // w0
  __int64 v9; // x8
  unsigned __int64 result; // x0

  v4 = a2;
  if ( !a4 || a2 > 0xFF )
    return a2;
  v5 = a4;
  v7 = (_QWORD *)(a1 + 16 * a2);
  do
  {
    v8 = ngtcp2_pcg32_rand_n(a3, (unsigned int)(v5 + 1));
    if ( v8 )
    {
      v9 = v8;
      *v7 = 0;
      v7[1] = v8;
    }
    else
    {
      *v7 = 0;
      v7[1] = 0;
      v9 = 1;
    }
    result = v4 + 1;
    v5 -= v9;
    if ( !v5 )
      break;
    v7 += 2;
  }
  while ( v4++ < 0xFF );
  return result;
}
