// sub_1000BB17C @ 0x1000bb17c
__int64 __fastcall sub_1000BB17C(__int64 a1, __int64 a2)
{
  NSData *v2; // x19
  DLWPacketTunnelProvider *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(+[NSData dataWithPbuf:](&OBJC_CLASS___NSData, "dataWithPbuf:", a2));
  v3 = objc_retainAutoreleasedReturnValue(+[DLWPacketTunnelProvider sharedInstance](&OBJC_CLASS___DLWPacketTunnelProvider, "sharedInstance"));
  -[DLWPacketTunnelProvider writePacket:protocol:](v3, "writePacket:protocol:", v2, 30);
  objc_release(v3);
  objc_release(v2);
  return 0;
}
