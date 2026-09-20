// -[GCDAsyncUdpSocket removeStreamsFromRunLoop] @ 0x10022c7bc
void __cdecl -[GCDAsyncUdpSocket removeStreamsFromRunLoop](GCDAsyncUdpSocket *self, SEL a2)
{
  void *v3; // x0

  if ( (self->flags & 0x20000) != 0 )
  {
    v3 = -[GCDAsyncUdpSocket class](self, "class");
    objc_msgSend(
      v3,
      "performSelector:onThread:withObject:waitUntilDone:",
      "removeStreamListener:",
      qword_100801888,
      self,
      1);
    self->flags &= ~0x20000u;
  }
}
