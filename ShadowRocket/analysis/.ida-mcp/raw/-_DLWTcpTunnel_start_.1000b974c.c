// -[DLWTcpTunnel start] @ 0x1000b974c size=0xe0
void __cdecl -[DLWTcpTunnel start](DLWTcpTunnel *self, SEL a2)
{
  DLWLogger *v3; // x20
  dispatch_time_t v4; // x20
  OS_dispatch_queue *v5; // x21
  _QWORD block[5]; // [xsp+8h] [xbp-48h] BYREF

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("tcp tunnel start"));
    objc_release(v3);
  }
  v4 = dispatch_time(0, 100000000);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpTunnel queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1000B982C;
  block[3] = &unk_100718448;
  block[4] = self;
  dispatch_after(v4, (dispatch_queue_t)v5, block);
  objc_release(v5);
}