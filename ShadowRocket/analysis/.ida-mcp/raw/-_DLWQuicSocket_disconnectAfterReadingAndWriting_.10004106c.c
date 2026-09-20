// -[DLWQuicSocket disconnectAfterReadingAndWriting] @ 0x10004106c
void __cdecl -[DLWQuicSocket disconnectAfterReadingAndWriting](DLWQuicSocket *self, SEL a2)
{
  NSObject *socketQueue; // x8
  _QWORD block[5]; // [xsp+8h] [xbp-28h] BYREF

  socketQueue = (NSObject *)self->socketQueue;
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1000410C4;
  block[3] = &unk_100718448;
  block[4] = self;
  dispatch_async(socketQueue, block);
}
