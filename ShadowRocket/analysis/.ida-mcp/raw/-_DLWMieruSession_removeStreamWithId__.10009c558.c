// -[DLWMieruSession removeStreamWithId:] @ 0x10009c558 size=0x11c
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWMieruSession removeStreamWithId:](DLWMieruSession *self, SEL a2, unsigned int a3)
{
  NSNumber *v4; // x19
  NSMutableDictionary *v5; // x22
  void *v6; // x21
  NSMutableDictionary *v7; // x22
  NSNumber *v8; // x23
  NSMutableDictionary *v9; // x22

  v4 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", *(_QWORD *)&a3));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession streams](self, "streams"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v4));
  objc_release(v5);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession protocolStreams](self, "protocolStreams"));
    v8 = objc_retainAutoreleasedReturnValue(
           +[NSNumber numberWithUnsignedInt:](
             &OBJC_CLASS___NSNumber,
             "numberWithUnsignedInt:",
             objc_msgSend(v6, "protocolSessionId")));
    -[NSMutableDictionary removeObjectForKey:](v7, "removeObjectForKey:", v8);
    objc_release(v8);
    objc_release(v7);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession streams](self, "streams"));
    -[NSMutableDictionary removeObjectForKey:](v9, "removeObjectForKey:", v4);
    objc_release(v9);
    if ( -[DLWMieruSession hasPendingUdpRetransmitPackets](self, "hasPendingUdpRetransmitPackets") )
      -[DLWMieruSession scheduleUdpRetransmitTimer](self, "scheduleUdpRetransmitTimer");
    else
      -[DLWMieruSession stopUdpRetransmitTimer](self, "stopUdpRetransmitTimer");
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}