// _tcp_tmr @ 0x1004425f8
__int64 tcp_tmr()
{
  __int64 result; // x0
  char v1; // w9

  result = tcp_fasttmr();
  v1 = byte_1008045D7++;
  if ( (v1 & 1) == 0 )
    return tcp_slowtmr(result);
  return result;
}
