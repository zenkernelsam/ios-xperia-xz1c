// -[DLWMuxSocket doReadEOF] @ 0x100050060
void __cdecl -[DLWMuxSocket doReadEOF](DLWMuxSocket *self, SEL a2)
{
  id v3; // x20

  self->flags |= 0x4000u;
  if ( (self->config & 1) != 0 && -[DLWServer supportsDatagram](self->server, "supportsDatagram") )
  {
    if ( -[NSMutableArray count](self->datagrams, "count") )
      return;
    goto LABEL_4;
  }
  if ( !-[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes") )
  {
LABEL_4:
    v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSocket connectionClosedError](self, "connectionClosedError"));
    -[DLWMuxSocket closeWithError:](self, "closeWithError:", v3);
    objc_release(v3);
  }
}
