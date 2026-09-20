// -[DLWMieruSession finishProtocolSessionWithId:] @ 0x1000a0200 size=0x98
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMieruSession finishProtocolSessionWithId:](DLWMieruSession *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x20
  NSMutableDictionary *v5; // x21
  NSNumber *v6; // x22
  void *v7; // x20

  v3 = *(_QWORD *)&a3;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession protocolStreams](self, "protocolStreams"));
  v6 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v3));
  v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v6));
  objc_release(v6);
  objc_release(v5);
  if ( v7 )
    -[DLWMieruSession finishStreamWithId:](self, "finishStreamWithId:", objc_msgSend(v7, "streamId"));
  objc_release(v7);
}