// -[DLWQuicSocket notifyDidWriteData] @ 0x10003dc18
void __cdecl -[DLWQuicSocket notifyDidWriteData](DLWQuicSocket *self, SEL a2)
{
  NSObject *socketQueue; // x0
  _QWORD block[5]; // [xsp+8h] [xbp-38h] BYREF

  -[DLWQuicSocket completeCurrentWrite](self, "completeCurrentWrite");
  socketQueue = (NSObject *)self->socketQueue;
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_10003DC7C;
  block[3] = &unk_100718448;
  block[4] = self;
  dispatch_async(socketQueue, block);
}
