// -[DLWNetworkUsageMonitor resume] @ 0x1000cd634
void __cdecl -[DLWNetworkUsageMonitor resume](DLWNetworkUsageMonitor *self, SEL a2)
{
  NSObject *queue; // x8
  _QWORD block[5]; // [xsp+8h] [xbp-28h] BYREF

  queue = (NSObject *)self->queue;
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1000CD68C;
  block[3] = &unk_100718448;
  block[4] = self;
  dispatch_async(queue, block);
}
