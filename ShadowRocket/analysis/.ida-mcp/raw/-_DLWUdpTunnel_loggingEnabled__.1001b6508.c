// -[DLWUdpTunnel loggingEnabled:] @ 0x1001b6508 size=0xd0
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWUdpTunnel loggingEnabled:](DLWUdpTunnel *self, SEL a2, bool a3)
{
  _BOOL8 v3; // x19
  DLWLogger *v5; // x21
  OS_dispatch_queue *v6; // x21
  _QWORD block[5]; // [xsp+10h] [xbp-50h] BYREF
  bool v8; // [xsp+38h] [xbp-28h]

  v3 = a3;
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("udp tunnel request logging enable => %d"), v3);
    objc_release(v5);
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1001B65D8;
  block[3] = &unk_1007183E8;
  block[4] = self;
  v8 = v3;
  dispatch_async((dispatch_queue_t)v6, block);
  objc_release(v6);
}