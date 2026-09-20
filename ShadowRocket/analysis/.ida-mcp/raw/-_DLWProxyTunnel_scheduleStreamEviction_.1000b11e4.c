// -[DLWProxyTunnel scheduleStreamEviction] @ 0x1000b11e4 size=0x100
void __cdecl -[DLWProxyTunnel scheduleStreamEviction](DLWProxyTunnel *self, SEL a2)
{
  DLWLogger *v3; // x20
  NSMutableDictionary *v4; // x21
  OS_dispatch_queue *v5; // x20
  _QWORD block[5]; // [xsp+8h] [xbp-48h] BYREF

  if ( !-[DLWProxyTunnel streamEvictionScheduled](self, "streamEvictionScheduled") )
  {
    if ( byte_100804E10 == 1 )
    {
      v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v4 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel streams](self, "streams"));
      -[DLWLogger log:format:](
        v3,
        "log:format:",
        3,
        CFSTR("proxy tunnel stream quota reached, total => %ld"),
        -[NSMutableDictionary count](v4, "count"));
      objc_release(v4);
      objc_release(v3);
    }
    -[DLWProxyTunnel setStreamEvictionScheduled:](self, "setStreamEvictionScheduled:", 1);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1000B12E4;
    block[3] = &unk_100718448;
    block[4] = self;
    dispatch_async((dispatch_queue_t)v5, block);
    objc_release(v5);
  }
}