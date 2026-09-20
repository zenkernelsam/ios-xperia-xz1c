// -[DLWTcpTunnel scheduleMatchForStream:delay:] @ 0x1000ba064 size=0x134
void __cdecl -[DLWTcpTunnel scheduleMatchForStream:delay:](DLWTcpTunnel *self, SEL a2, id a3, unsigned __int64 a4)
{
  void *v6; // x19
  NSMutableDictionary *v7; // x22
  void *v8; // x23
  DLWTcpMatchScheduler *v9; // x21
  id v10; // x0
  OS_dispatch_queue *v11; // x22
  _QWORD block[5]; // [xsp+8h] [xbp-68h] BYREF
  id v13; // [xsp+30h] [xbp-40h]
  unsigned __int64 v14; // [xsp+38h] [xbp-38h]

  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "uuid"));
  if ( v6 )
  {
    if ( !dispatch_get_specific(&off_10071AA10) )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWTcpTunnel queue](self, "queue"));
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_1000BA198;
      block[3] = &unk_100718920;
      block[4] = self;
      v13 = objc_retain(v6);
      v14 = a4;
      dispatch_async((dispatch_queue_t)v11, block);
      objc_release(v11);
      v10 = v13;
      goto LABEL_6;
    }
    v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpTunnel streams](self, "streams"));
    v8 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v7, "objectForKeyedSubscript:", v6));
    objc_release(v8);
    objc_release(v7);
    if ( v8 )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpTunnel matchScheduler](self, "matchScheduler"));
      -[DLWTcpMatchScheduler scheduleUUID:delay:](v9, "scheduleUUID:delay:", v6, a4);
      v10 = v9;
LABEL_6:
      objc_release(v10);
    }
  }
  objc_release(v6);
}