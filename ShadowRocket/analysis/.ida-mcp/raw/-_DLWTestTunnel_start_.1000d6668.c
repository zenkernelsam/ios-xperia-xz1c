// -[DLWTestTunnel start] @ 0x1000d6668 size=0x9c
void __cdecl -[DLWTestTunnel start](DLWTestTunnel *self, SEL a2)
{
  dispatch_time_t v3; // x20
  OS_dispatch_queue *v4; // x21
  _QWORD block[5]; // [xsp+8h] [xbp-48h] BYREF

  v3 = dispatch_time(0, 300000000);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1000D6704;
  block[3] = &unk_100718448;
  block[4] = self;
  dispatch_after(v3, (dispatch_queue_t)v4, block);
  objc_release(v4);
}