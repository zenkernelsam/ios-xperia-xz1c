// _tcp_init @ 0x1004425cc
__int64 tcp_init()
{
  __int64 result; // x0

  result = rand();
  word_1007FF2B8 = result | 0xC000;
  return result;
}
