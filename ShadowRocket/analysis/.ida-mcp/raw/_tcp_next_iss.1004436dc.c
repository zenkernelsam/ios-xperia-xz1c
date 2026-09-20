// _tcp_next_iss @ 0x1004436dc
__int64 tcp_next_iss()
{
  __int64 result; // x0

  result = (unsigned int)(dword_1007FF2BC + tcp_ticks);
  dword_1007FF2BC += tcp_ticks;
  return result;
}
