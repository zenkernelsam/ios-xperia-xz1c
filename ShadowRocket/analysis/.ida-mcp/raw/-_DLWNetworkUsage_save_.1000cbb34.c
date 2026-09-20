// -[DLWNetworkUsage save] @ 0x1000cbb34
void __cdecl -[DLWNetworkUsage save](DLWNetworkUsage *self, SEL a2)
{
  NSObject *queue; // x8
  _QWORD block[5]; // [xsp+8h] [xbp-28h] BYREF

  queue = (NSObject *)self->queue;
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1000CBB8C;
  block[3] = &unk_100718448;
  block[4] = self;
  dispatch_sync(queue, block);
}
