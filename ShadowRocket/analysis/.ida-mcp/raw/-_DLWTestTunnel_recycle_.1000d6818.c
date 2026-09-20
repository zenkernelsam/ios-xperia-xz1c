// -[DLWTestTunnel recycle] @ 0x1000d6818 size=0x74
void __cdecl -[DLWTestTunnel recycle](DLWTestTunnel *self, SEL a2)
{
  OS_dispatch_queue *v3; // x20
  _QWORD block[5]; // [xsp+8h] [xbp-38h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1000D688C;
  block[3] = &unk_100718448;
  block[4] = self;
  dispatch_sync((dispatch_queue_t)v3, block);
  objc_release(v3);
}