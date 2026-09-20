// -[DLWXUDPPacketParser initWithBackend:] @ 0x1000cdc90
DLWXUDPPacketParser *__cdecl -[DLWXUDPPacketParser initWithBackend:](DLWXUDPPacketParser *self, SEL a2, id a3)
{
  id v4; // x19
  DLWXUDPPacketParser *v5; // x0
  DLWXUDPPacketParser *v6; // x20
  __int64 v7; // x1
  __int64 v8; // x0
  NSMutableArray *packets; // x8
  objc_super v11; // [xsp+0h] [xbp-20h] BYREF

  v4 = objc_retain(a3);
  v11.receiver = self;
  v11.super_class = (Class)&OBJC_CLASS___DLWXUDPPacketParser;
  v5 = -[DLWXUDPPacketParser init](&v11, "init");
  v6 = v5;
  if ( v5 )
  {
    objc_storeWeak((id *)&v5->_backend, v4);
    v6->state = 0;
    v6->payload = 0;
    v8 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v7);
    packets = v6->packets;
    v6->packets = (NSMutableArray *)v8;
    objc_release(packets);
  }
  objc_release(v4);
  return v6;
}
