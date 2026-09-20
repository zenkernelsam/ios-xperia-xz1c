// -[DLWPacketTunnelProvider writePacket:protocol:] @ 0x10010549c size=0xf0
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWPacketTunnelProvider writePacket:protocol:](DLWPacketTunnelProvider *self, SEL a2, id a3, int a4)
{
  __int64 v4; // x19
  NSArray *v6; // x21
  NSNumber *v7; // x19
  NSArray *v8; // x22
  void *v9; // x19
  NSNumber *v10; // [xsp+0h] [xbp-30h] BYREF

  v4 = *(_QWORD *)&a4;
  v6 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObject:](&OBJC_CLASS___NSArray, "arrayWithObject:", a3));
  v7 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v4));
  v10 = v7;
  v8 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v10, 1));
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider packetFlow](self, "packetFlow"));
  objc_msgSend(v9, "writePackets:withProtocols:", v6, v8);
  objc_release(v9);
  objc_release(v8);
  objc_release(v6);
}