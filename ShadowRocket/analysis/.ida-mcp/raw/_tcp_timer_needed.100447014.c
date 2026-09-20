// _tcp_timer_needed @ 0x100447014
__int64 tcp_timer_needed()
{
  __int64 result; // x0

  if ( (byte_100804648 & 1) == 0 && __PAIR128__(tcp_tw_pcbs, tcp_active_pcbs) != 0 )
  {
    byte_100804648 = 1;
    if ( off_100804638 )
      return off_100804638(sub_10044706C, qword_100804640);
  }
  return result;
}
