// -[DLWTcpTunnel cancelMatchForStream:] @ 0x1000ba224 size=0xec
void __cdecl -[DLWTcpTunnel cancelMatchForStream:](DLWTcpTunnel *self, SEL a2, id a3)
{
  void *v4; // x19
  DLWTcpMatchScheduler *v5; // x20
  id v6; // x0
  OS_dispatch_queue *v7; // x21
  _QWORD v8[5]; // [xsp+0h] [xbp-50h] BYREF
  id v9; // [xsp+28h] [xbp-28h]

  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "uuid"));
  if ( v4 )
  {
    if ( dispatch_get_specific(&off_10071AA10) )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpTunnel matchScheduler](self, "matchScheduler"));
      -[DLWTcpMatchScheduler cancelUUID:](v5, "cancelUUID:", v4);
      v6 = v5;
    }
    else
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpTunnel queue](self, "queue"));
      v8[0] = _NSConcreteStackBlock;
      v8[1] = 3254779904LL;
      v8[2] = sub_1000BA310;
      v8[3] = &unk_1007186A0;
      v8[4] = self;
      v9 = objc_retain(v4);
      dispatch_async((dispatch_queue_t)v7, v8);
      objc_release(v7);
      v6 = v9;
    }
    objc_release(v6);
  }
  objc_release(v4);
}