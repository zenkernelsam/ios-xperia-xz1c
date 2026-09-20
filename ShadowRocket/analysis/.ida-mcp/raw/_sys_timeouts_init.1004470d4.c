// _sys_timeouts_init @ 0x1004470d4
__int64 sys_timeouts_init()
{
  int v0; // w0

  v0 = sys_now();
  return sub_100447150((unsigned int)(v0 + 1000), sub_1004470FC, &unk_100732720);
}
