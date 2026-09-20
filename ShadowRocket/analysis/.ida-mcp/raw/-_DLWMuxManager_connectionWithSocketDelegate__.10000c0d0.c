// -[DLWMuxManager connectionWithSocketDelegate:] @ 0x10000c0d0
id __cdecl -[DLWMuxManager connectionWithSocketDelegate:](DLWMuxManager *self, SEL a2, id a3)
{
  id v4; // x20
  __int64 v5; // x21
  DLWMuxConnection *v6; // x22
  NSMutableDictionary *v7; // x19
  NSNumber *v8; // x20

  v4 = objc_retain(a3);
  v5 = -[DLWMuxManager nextStreamId](self, "nextStreamId");
  -[DLWMuxManager setNextStreamId:](self, "setNextStreamId:", (unsigned __int16)(v5 + 1));
  v6 = -[DLWMuxConnection initWithSessionDelegate:socketDelegate:streamId:](
         objc_alloc(&OBJC_CLASS___DLWMuxConnection),
         "initWithSessionDelegate:socketDelegate:streamId:",
         self,
         v4,
         v5);
  objc_release(v4);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxManager connections](self, "connections"));
  v8 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedShort:](&OBJC_CLASS___NSNumber, "numberWithUnsignedShort:", v5));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v7, "setObject:forKeyedSubscript:", v6, v8);
  objc_release(v8);
  objc_release(v7);
  return objc_autoreleaseReturnValue(v6);
}
