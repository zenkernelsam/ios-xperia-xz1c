// -[DLWSSHSession completeCurrentWrite] @ 0x1000e8a58 size=0x8c
void __cdecl -[DLWSSHSession completeCurrentWrite](DLWSSHSession *self, SEL a2)
{
  DLWSSHWritePacket *currentWrite; // x0
  OS_dispatch_queue *v4; // x20
  _QWORD block[5]; // [xsp+8h] [xbp-38h] BYREF

  currentWrite = self->currentWrite;
  self->currentWrite = 0;
  objc_release(currentWrite);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1000E8AE4;
  block[3] = &unk_100718448;
  block[4] = self;
  dispatch_async((dispatch_queue_t)v4, block);
  objc_release(v4);
}