// -[DLWMieruSession createStreamWithId:] @ 0x10009c42c size=0x108
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWMieruSession createStreamWithId:](DLWMieruSession *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x20
  void *v5; // x19
  NSMutableDictionary *v6; // x22
  NSNumber *v7; // x20
  NSMutableDictionary *v8; // x20
  NSNumber *v9; // x21

  v3 = *(_QWORD *)&a3;
  v5 = (void *)objc_opt_new(&OBJC_CLASS___DLWMieruStream, a2);
  objc_msgSend(v5, "setStreamId:", v3);
  objc_msgSend(v5, "setProtocolSessionId:", -[DLWMieruSession nextProtocolSessionId](self, "nextProtocolSessionId"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession streams](self, "streams"));
  v7 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v3));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v6, "setObject:forKeyedSubscript:", v5, v7);
  objc_release(v7);
  objc_release(v6);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession protocolStreams](self, "protocolStreams"));
  v9 = objc_retainAutoreleasedReturnValue(
         +[NSNumber numberWithUnsignedInt:](
           &OBJC_CLASS___NSNumber,
           "numberWithUnsignedInt:",
           objc_msgSend(v5, "protocolSessionId")));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v8, "setObject:forKeyedSubscript:", v5, v9);
  objc_release(v9);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v5);
}