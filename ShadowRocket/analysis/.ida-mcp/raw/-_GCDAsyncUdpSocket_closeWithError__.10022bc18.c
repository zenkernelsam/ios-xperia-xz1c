// -[GCDAsyncUdpSocket closeWithError:] @ 0x10022bc18
void __cdecl -[GCDAsyncUdpSocket closeWithError:](GCDAsyncUdpSocket *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned int flags; // w21

  v4 = objc_retain(a3);
  if ( self->currentSend )
    -[GCDAsyncUdpSocket endCurrentSend](self, "endCurrentSend");
  -[NSMutableArray removeAllObjects](self->sendQueue, "removeAllObjects");
  flags = self->flags;
  -[GCDAsyncUdpSocket removeStreamsFromRunLoop](self, "removeStreamsFromRunLoop");
  -[GCDAsyncUdpSocket closeReadAndWriteStreams](self, "closeReadAndWriteStreams");
  -[GCDAsyncUdpSocket closeSockets](self, "closeSockets");
  self->flags = 0;
  if ( (flags & 1) != 0 )
    -[GCDAsyncUdpSocket notifyDidCloseWithError:](self, "notifyDidCloseWithError:", v4);
  objc_release(v4);
}
