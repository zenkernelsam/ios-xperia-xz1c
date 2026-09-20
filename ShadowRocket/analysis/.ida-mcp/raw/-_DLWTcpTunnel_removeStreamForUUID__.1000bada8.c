// -[DLWTcpTunnel removeStreamForUUID:] @ 0x1000bada8 size=0x24c
void __cdecl -[DLWTcpTunnel removeStreamForUUID:](DLWTcpTunnel *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableDictionary *v5; // x22
  void *v6; // x20
  DLWTcpMatchScheduler *v7; // x22
  id v8; // x22
  NSMutableDictionary *v9; // x23
  DLWLogger *v10; // x23
  const __CFString *v11; // x0
  __CFString *v12; // x24
  int v13; // w26
  const __CFString *v14; // x25
  const __CFString *v15; // x0
  const __CFString *v16; // x0
  void *v17; // x27
  NSMutableDictionary *v18; // x28
  OS_dispatch_queue *v19; // x21
  __CFString *v20; // [xsp+28h] [xbp-88h]
  __CFString *v21; // [xsp+30h] [xbp-80h]
  _QWORD block[5]; // [xsp+38h] [xbp-78h] BYREF

  v4 = objc_retain(a3);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpTunnel streams](self, "streams"));
    v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v4));
    objc_release(v5);
    if ( v6 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpTunnel matchScheduler](self, "matchScheduler"));
      -[DLWTcpMatchScheduler cancelUUID:](v7, "cancelUUID:", v4);
      objc_release(v7);
      v8 = objc_retain(v6);
      v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpTunnel streams](self, "streams"));
      -[NSMutableDictionary removeObjectForKey:](v9, "removeObjectForKey:", v4);
      objc_release(v9);
      if ( byte_100804E10 == 1 )
      {
        v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "domain"));
        v12 = (__CFString *)v11;
        if ( v11 )
        {
          v13 = 0;
          v14 = v11;
        }
        else
        {
          v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "host"));
          if ( v15 )
          {
            v13 = 0;
            v21 = (__CFString *)v15;
            v14 = v15;
          }
          else
          {
            v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "destination"));
            v20 = (__CFString *)v16;
            v21 = 0;
            if ( v16 )
              v14 = v16;
            else
              v14 = CFSTR("none");
            v13 = 1;
          }
        }
        v17 = objc_msgSend(v8, "port");
        v18 = objc_retainAutoreleasedReturnValue(-[DLWTcpTunnel streams](self, "streams"));
        -[DLWLogger log:format:](
          v10,
          "log:format:",
          3,
          CFSTR("tcp stream <%@> remove host => %@ port => %hu total => %ld"),
          v4,
          v14,
          v17,
          -[NSMutableDictionary count](v18, "count"));
        objc_release(v18);
        if ( v13 )
          objc_release(v20);
        if ( !v12 )
          objc_release(v21);
        objc_release(v12);
        objc_release(v10);
      }
      v19 = objc_retainAutoreleasedReturnValue(-[DLWTcpTunnel queue](self, "queue"));
      block[0] = _NSConcreteStackBlock;
      block[1] = 3221225472LL;
      block[2] = sub_1000BAFF4;
      block[3] = &unk_100718780;
      block[4] = v8;
      dispatch_async((dispatch_queue_t)v19, block);
      objc_release(v19);
    }
    objc_release(v6);
  }
  objc_release(v4);
}