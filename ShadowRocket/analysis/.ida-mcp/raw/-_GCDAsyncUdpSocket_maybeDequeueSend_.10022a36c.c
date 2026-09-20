// -[GCDAsyncUdpSocket maybeDequeueSend] @ 0x10022a36c
void __cdecl -[GCDAsyncUdpSocket maybeDequeueSend](GCDAsyncUdpSocket *self, SEL a2)
{
  void *v2; // x29
  void *v3; // x30
  unsigned int v5; // w21
  id v6; // x0
  void *v7; // x20
  GCDAsyncUdpSendPacket *v8; // x0
  GCDAsyncUdpSendPacket *currentSend; // x8
  GCDAsyncUdpSendPacket *v10; // x8
  GCDAsyncUdpSendPacket *v11; // x0
  id v12[7]; // [xsp+8h] [xbp-38h] BYREF

  if ( !self->currentSend )
  {
    v12[5] = v2;
    v12[6] = v3;
    if ( (self->flags & 1) == 0 )
    {
      v12[0] = 0;
      v5 = -[GCDAsyncUdpSocket createSockets:](self, "createSockets:", v12);
      v6 = objc_retain(v12[0]);
      v7 = v6;
      if ( !v5 )
      {
        -[GCDAsyncUdpSocket closeWithError:](self, "closeWithError:", v6);
        objc_release(v7);
        return;
      }
      objc_release(v6);
    }
    if ( -[NSMutableArray count](self->sendQueue, "count") )
    {
      while ( 1 )
      {
        v8 = (GCDAsyncUdpSendPacket *)objc_retainAutoreleasedReturnValue(-[NSMutableArray popObject](self->sendQueue, "popObject"));
        currentSend = self->currentSend;
        self->currentSend = v8;
        objc_release(currentSend);
        if ( (unsigned int)-[GCDAsyncUdpSendPacket isKindOfClass:](
                             self->currentSend,
                             "isKindOfClass:",
                             +[GCDAsyncUdpSpecialPacket class](&OBJC_CLASS___GCDAsyncUdpSpecialPacket, "class")) )
        {
          -[GCDAsyncUdpSocket maybeConnect](self, "maybeConnect");
          return;
        }
        v10 = self->currentSend;
        if ( !v10->resolveError )
          break;
        -[GCDAsyncUdpSocket notifyDidNotSendDataWithTag:dueToError:](
          self,
          "notifyDidNotSendDataWithTag:dueToError:",
          v10->tag);
        v11 = self->currentSend;
        self->currentSend = 0;
        objc_release(v11);
        if ( !-[NSMutableArray count](self->sendQueue, "count") )
          goto LABEL_13;
      }
      -[GCDAsyncUdpSocket doPreSend](self, "doPreSend");
    }
LABEL_13:
    if ( !self->currentSend && (self->flags & 0x8000) != 0 )
      -[GCDAsyncUdpSocket closeWithError:](self, "closeWithError:", 0);
  }
}
