// -[DLWProxyTunnel update] @ 0x1000b0f48 size=0x74
void __cdecl -[DLWProxyTunnel update](DLWProxyTunnel *self, SEL a2)
{
  OS_dispatch_queue *v3; // x20
  _QWORD block[5]; // [xsp+8h] [xbp-38h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1000B0FBC;
  block[3] = &unk_100718448;
  block[4] = self;
  dispatch_async((dispatch_queue_t)v3, block);
  objc_release(v3);
}