// -[DLWKcpSession schedulePendingRetry] @ 0x10016e3f8 size=0xc4
void __cdecl -[DLWKcpSession schedulePendingRetry](DLWKcpSession *self, SEL a2)
{
  unsigned int flags; // w8
  dispatch_time_t v4; // x20
  OS_dispatch_queue *v5; // x21
  _QWORD block[5]; // [xsp+8h] [xbp-48h] BYREF

  self->flags &= ~8u;
  -[DLWKcpSession suspendWriteSource](self, "suspendWriteSource");
  flags = self->flags;
  if ( (flags & 0x100) == 0 )
  {
    self->flags = flags | 0x100;
    v4 = dispatch_time(0, 10000000);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_10016E4BC;
    block[3] = &unk_10071CCF0;
    block[4] = self;
    dispatch_after(v4, (dispatch_queue_t)v5, block);
    objc_release(v5);
  }
}