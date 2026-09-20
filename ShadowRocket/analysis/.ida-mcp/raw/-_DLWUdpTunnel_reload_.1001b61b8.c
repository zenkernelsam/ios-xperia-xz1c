// -[DLWUdpTunnel reload] @ 0x1001b61b8 size=0xbc
void __cdecl -[DLWUdpTunnel reload](DLWUdpTunnel *self, SEL a2)
{
  DLWLogger *v3; // x20
  OS_dispatch_queue *v4; // x20
  _QWORD block[5]; // [xsp+8h] [xbp-38h] BYREF

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("udp tunnel reload options"));
    objc_release(v3);
  }
  v4 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1001B6274;
  block[3] = &unk_100718448;
  block[4] = self;
  dispatch_async((dispatch_queue_t)v4, block);
  objc_release(v4);
}