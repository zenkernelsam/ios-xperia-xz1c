// -[GCDAsyncUdpSocket addStreamsToRunLoop:] @ 0x10022c68c
bool __cdecl -[GCDAsyncUdpSocket addStreamsToRunLoop:](GCDAsyncUdpSocket *self, SEL a2, id *a3)
{
  void *v4; // x0

  if ( (self->flags & 0x20000) == 0 )
  {
    objc_msgSend(-[GCDAsyncUdpSocket class](self, "class", a3), "startListenerThreadIfNeeded");
    v4 = -[GCDAsyncUdpSocket class](self, "class");
    objc_msgSend(
      v4,
      "performSelector:onThread:withObject:waitUntilDone:",
      "addStreamListener:",
      qword_100801888,
      self,
      1);
    self->flags |= 0x20000u;
  }
  return 1;
}
