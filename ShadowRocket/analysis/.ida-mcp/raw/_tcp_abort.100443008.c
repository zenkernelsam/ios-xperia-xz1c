// _tcp_abort @ 0x100443008
__int64 __fastcall tcp_abort(__int64 a1)
{
  return tcp_abandon(a1, 1);
}
