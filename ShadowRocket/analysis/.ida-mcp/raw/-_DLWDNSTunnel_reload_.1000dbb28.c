// -[DLWDNSTunnel reload] @ 0x1000dbb28 size=0xbc
void __cdecl -[DLWDNSTunnel reload](DLWDNSTunnel *self, SEL a2)
{
  DLWLogger *v3; // x20
  OS_dispatch_queue *v4; // x20
  _QWORD block[5]; // [xsp+8h] [xbp-38h] BYREF

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v3, "log:format:", 2, CFSTR("dns tunnel reload"));
    objc_release(v3);
  }
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1000DBBE4;
  block[3] = &unk_100718448;
  block[4] = self;
  dispatch_sync((dispatch_queue_t)v4, block);
  objc_release(v4);
}