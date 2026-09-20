// -[DLWAnyTLSPacketParser init] @ 0x1001a3950
DLWAnyTLSPacketParser *__cdecl -[DLWAnyTLSPacketParser init](DLWAnyTLSPacketParser *self, SEL a2)
{
  DLWAnyTLSPacketParser *v2; // x0
  __int64 v3; // x1
  DLWAnyTLSPacketParser *v4; // x19
  __int64 v5; // x0
  NSMutableArray *packets; // x8
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWAnyTLSPacketParser;
  v2 = -[DLWAnyTLSPacketParser init](&v8, "init");
  v4 = v2;
  if ( v2 )
  {
    v2->state = 0;
    v2->payload = 0;
    v5 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v3);
    packets = v4->packets;
    v4->packets = (NSMutableArray *)v5;
    objc_release(packets);
  }
  return v4;
}
