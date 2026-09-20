// -[DLWUoTPacketParser initWithBackend:] @ 0x100110e10
DLWUoTPacketParser *__cdecl -[DLWUoTPacketParser initWithBackend:](DLWUoTPacketParser *self, SEL a2, id a3)
{
  DLWUoTBackend *v4; // x19
  DLWUoTPacketParser *v5; // x0
  DLWUoTPacketParser *v6; // x20
  __int64 v7; // x1
  char v8; // w8
  __int64 v9; // x0
  NSMutableArray *packets; // x8
  objc_super v12; // [xsp+0h] [xbp-20h] BYREF

  v4 = (DLWUoTBackend *)objc_retain(a3);
  v12.receiver = self;
  v12.super_class = (Class)&OBJC_CLASS___DLWUoTPacketParser;
  v5 = -[DLWUoTPacketParser init](&v12, "init");
  v6 = v5;
  if ( v5 )
  {
    v5->_backend = v4;
    if ( -[DLWUoTBackend isTrustTunnel](v4, "isTrustTunnel") )
    {
      v8 = 7;
    }
    else
    {
      if ( -[DLWUoTBackend isUoTVersion2](v6->_backend, "isUoTVersion2") )
      {
        v8 = 0;
        v6->state = 0;
LABEL_8:
        v6->first = v8;
        v6->payload = 0;
        v9 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v7);
        packets = v6->packets;
        v6->packets = (NSMutableArray *)v9;
        objc_release(packets);
        goto LABEL_9;
      }
      v8 = 3;
    }
    v6->state = v8;
    goto LABEL_8;
  }
LABEL_9:
  objc_release(v4);
  return v6;
}
