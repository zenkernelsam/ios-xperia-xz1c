// -[GCDAsyncSocket startTLS:] @ 0x10021ea8c
void __cdecl -[GCDAsyncSocket startTLS:](GCDAsyncSocket *self, SEL a2, id a3)
{
  NSDictionary *v4; // x19
  GCDAsyncSpecialPacket *v5; // x0
  NSObject *socketQueue; // x21
  GCDAsyncSpecialPacket *v7; // x20
  _QWORD v8[5]; // [xsp+0h] [xbp-50h] BYREF
  id v9; // [xsp+28h] [xbp-28h]

  v4 = (NSDictionary *)objc_retain(a3);
  if ( !v4 )
    v4 = objc_retainAutoreleasedReturnValue(+[NSDictionary dictionary](&OBJC_CLASS___NSDictionary, "dictionary"));
  v5 = -[GCDAsyncSpecialPacket initWithTLSSettings:](
         objc_alloc(&OBJC_CLASS___GCDAsyncSpecialPacket),
         "initWithTLSSettings:",
         v4);
  socketQueue = (NSObject *)self->socketQueue;
  v8[0] = _NSConcreteStackBlock;
  v8[1] = 3254779904LL;
  v8[2] = sub_10021EB54;
  v8[3] = &unk_1007186A0;
  v8[4] = self;
  v9 = v5;
  v7 = objc_retain(v5);
  dispatch_async(socketQueue, v8);
  objc_release(v9);
  objc_release(v7);
  objc_release(v4);
}
