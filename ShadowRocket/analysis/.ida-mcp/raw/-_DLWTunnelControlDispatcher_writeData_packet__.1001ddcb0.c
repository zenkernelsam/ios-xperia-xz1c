// -[DLWTunnelControlDispatcher writeData:packet:] @ 0x1001ddcb0 size=0x194
void __cdecl -[DLWTunnelControlDispatcher writeData:packet:](DLWTunnelControlDispatcher *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  DLWPacketTunnelProvider *v8; // x21
  id v9; // x22
  void *v10; // x23
  NSArray *v11; // x24
  NSNumber *v12; // x25
  NSArray *v13; // x26
  NSNumber *v14; // [xsp+8h] [xbp-58h] BYREF
  id v15; // [xsp+10h] [xbp-50h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWTunnelControlDispatcher provider](self, "provider"));
  if ( v8 && objc_msgSend(v6, "length") )
  {
    v9 = objc_retainAutoreleasedReturnValue(+[DLWUdpSocket packetWithHeader:data:](&OBJC_CLASS___DLWUdpSocket, "packetWithHeader:data:", v7, v6));
    if ( objc_msgSend(v9, "length") )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider packetFlow](v8, "packetFlow"));
      v15 = v9;
      v11 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v15, 1));
      v12 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 2));
      v14 = v12;
      v13 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v14, 1));
      objc_msgSend(v10, "writePackets:withProtocols:", v11, v13);
      objc_release(v13);
      objc_release(v12);
      objc_release(v11);
      objc_release(v10);
    }
    objc_release(v9);
  }
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
}