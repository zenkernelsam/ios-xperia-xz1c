// _mem_init @ 0x10043f708
double mem_init()
{
  unsigned __int64 v0; // x8

  v0 = ((unsigned __int64)&ram_heap + 7) & 0xFFFFFFFFFFFFFFF8LL;
  qword_100804538 = v0;
  *(_QWORD *)v0 = 0x200000;
  *(_BYTE *)(v0 + 8) = 0;
  qword_100804540 = (((unsigned __int64)&ram_heap + 7) & 0xFFFFFFFFFFFFFFF8LL) + 0x200000;
  *(_BYTE *)(v0 + (unsigned int)&loc_100200008) = 1;
  *(_QWORD *)(v0 + (unsigned int)&loc_100200000) = 0x20000000200000LL;
  qword_100804548 = ((unsigned __int64)&ram_heap + 7) & 0xFFFFFFFFFFFFFFF8LL;
  return 4.45014772e-308;
}
