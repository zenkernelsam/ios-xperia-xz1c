// -[GCDAsyncUdpSocket doSendTimeout] @ 0x10022aadc
void __cdecl -[GCDAsyncUdpSocket doSendTimeout](GCDAsyncUdpSocket *self, SEL a2)
{
  signed __int64 tag; // x20
  id v4; // x21

  tag = self->currentSend->tag;
  v4 = objc_retainAutoreleasedReturnValue(-[GCDAsyncUdpSocket sendTimeoutError](self, "sendTimeoutError"));
  -[GCDAsyncUdpSocket notifyDidNotSendDataWithTag:dueToError:](self, "notifyDidNotSendDataWithTag:dueToError:", tag, v4);
  objc_release(v4);
  -[GCDAsyncUdpSocket endCurrentSend](self, "endCurrentSend");
  -[GCDAsyncUdpSocket maybeDequeueSend](self, "maybeDequeueSend");
}
