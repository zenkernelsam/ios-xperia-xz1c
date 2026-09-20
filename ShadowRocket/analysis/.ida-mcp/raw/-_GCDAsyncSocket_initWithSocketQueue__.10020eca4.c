// -[GCDAsyncSocket initWithSocketQueue:] @ 0x10020eca4
GCDAsyncSocket *__cdecl -[GCDAsyncSocket initWithSocketQueue:](GCDAsyncSocket *self, SEL a2, id a3)
{
  return -[GCDAsyncSocket initWithDelegate:delegateQueue:socketQueue:](
           self,
           "initWithDelegate:delegateQueue:socketQueue:",
           0,
           0,
           a3);
}
