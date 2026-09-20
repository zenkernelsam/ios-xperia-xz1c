// -[DLWMuxSocket muxConnection:didConnectToAddress:] @ 0x1000511e4
void __cdecl -[DLWMuxSocket muxConnection:didConnectToAddress:](DLWMuxSocket *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  __int64 v6; // x1
  NSObject *socketQueue; // x21
  _QWORD v8[5]; // [xsp+0h] [xbp-50h] BYREF
  id v9; // [xsp+28h] [xbp-28h]

  v5 = objc_retain(a4);
  if ( (unsigned int)sub_10000A884(v5, v6) )
  {
    -[DLWMuxSocket didConnect:address:](self, "didConnect:address:", (unsigned int)self->stateIndex, v5);
  }
  else
  {
    socketQueue = (NSObject *)self->socketQueue;
    v8[0] = _NSConcreteStackBlock;
    v8[1] = 3254779904LL;
    v8[2] = sub_100051294;
    v8[3] = &unk_1007186A0;
    v8[4] = self;
    v9 = objc_retain(v5);
    dispatch_async(socketQueue, v8);
    objc_release(v9);
  }
  objc_release(v5);
}
