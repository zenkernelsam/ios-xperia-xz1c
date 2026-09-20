// _ngtcp2_rst_on_ack_recv @ 0x100494748
unsigned __int64 *__fastcall ngtcp2_rst_on_ack_recv(unsigned __int64 *result, __int64 a2)
{
  unsigned __int64 v2; // x8
  unsigned __int64 v3; // x8
  unsigned __int64 v4; // x9
  bool v5; // cf

  v2 = result[13];
  if ( v2 && result[10] > v2 )
    result[13] = 0;
  if ( result[3] != -1 )
  {
    v3 = result[6];
    if ( v3 <= result[7] )
      v3 = result[7];
    v4 = result[10] - result[2];
    *result = v3;
    result[1] = v4;
    if ( v3 )
      v5 = v3 >= *(_QWORD *)(a2 + 8);
    else
      v5 = 0;
    if ( v5 )
      *(_QWORD *)(a2 + 152) = 1000000000 * v4 / v3;
  }
  return result;
}
