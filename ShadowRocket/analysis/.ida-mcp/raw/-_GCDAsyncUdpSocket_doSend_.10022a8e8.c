// -[GCDAsyncUdpSocket doSend] @ 0x10022a8e8
void __cdecl -[GCDAsyncUdpSocket doSend](GCDAsyncUdpSocket *self, SEL a2)
{
  unsigned int flags; // w22
  const void *v4; // x20
  size_t v5; // x21
  GCDAsyncUdpSendPacket *currentSend; // x8
  const sockaddr *v7; // x22
  socklen_t v8; // w5
  int socket6FD; // w0
  int socket4FD; // w0
  ssize_t v11; // x0
  ssize_t v12; // x20
  unsigned int v13; // w8
  id v14; // x0
  void *v15; // x21

  flags = self->flags;
  v4 = -[NSData bytes](self->currentSend->buffer, "bytes");
  v5 = -[NSData length](self->currentSend->buffer, "length");
  currentSend = self->currentSend;
  if ( (flags & 8) != 0 )
  {
    if ( currentSend->addressFamily == 2 )
      socket4FD = self->socket4FD;
    else
      socket4FD = self->socket6FD;
    v11 = send(socket4FD, v4, v5, 0);
  }
  else
  {
    v7 = -[NSData bytes](currentSend->address, "bytes");
    v8 = (unsigned int)-[NSData length](self->currentSend->address, "length");
    if ( self->currentSend->addressFamily == 2 )
      socket6FD = self->socket4FD;
    else
      socket6FD = self->socket6FD;
    v11 = sendto(socket6FD, v4, v5, 0, v7, v8);
  }
  v12 = v11;
  v13 = self->flags;
  if ( (v13 & 2) == 0 )
  {
    v13 |= 2u;
    self->flags = v13;
  }
  if ( !v11 )
    goto LABEL_17;
  if ( (v11 & 0x8000000000000000LL) == 0 )
  {
LABEL_14:
    self->countOfBytesSent += v12;
    -[GCDAsyncUdpSocket notifyDidSendDataWithTag:](self, "notifyDidSendDataWithTag:", self->currentSend->tag);
    -[GCDAsyncUdpSocket endCurrentSend](self, "endCurrentSend");
    -[GCDAsyncUdpSocket maybeDequeueSend](self, "maybeDequeueSend");
    return;
  }
  if ( *__error() == 35 )
  {
    v13 = self->flags;
LABEL_17:
    if ( (v13 & 0x1000) == 0 )
    {
      -[GCDAsyncUdpSocket resumeSend4Source](self, "resumeSend4Source");
      v13 = self->flags;
    }
    if ( (v13 & 0x2000) == 0 )
      -[GCDAsyncUdpSocket resumeSend6Source](self, "resumeSend6Source");
    if ( !self->sendTimer && self->currentSend->timeout >= 0.0 )
      -[GCDAsyncUdpSocket setupSendTimerWithTimeout:](self, "setupSendTimerWithTimeout:");
    return;
  }
  v14 = objc_retainAutoreleasedReturnValue(-[GCDAsyncUdpSocket errnoErrorWithReason:](self, "errnoErrorWithReason:", CFSTR("Error in send() function.")));
  if ( !v14 )
    goto LABEL_14;
  v15 = v14;
  -[GCDAsyncUdpSocket closeWithError:](self, "closeWithError:", v14);
  objc_release(v15);
}
