// -[DLWPacketCounterGenerator generate] @ 0x10015384c
id __cdecl -[DLWPacketCounterGenerator generate](DLWPacketCounterGenerator *self, SEL a2)
{
  unsigned __int64 v2; // x8
  unsigned __int64 v4; // [xsp+8h] [xbp-8h] BYREF

  v2 = atomic_load((unsigned __int64 *)&qword_100801728);
  v4 = bswap64(v2);
  return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v4, 8)));
}
