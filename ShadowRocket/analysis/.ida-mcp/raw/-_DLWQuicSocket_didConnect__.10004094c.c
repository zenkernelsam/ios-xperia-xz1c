// -[DLWQuicSocket didConnect:] @ 0x10004094c
void __cdecl -[DLWQuicSocket didConnect:](DLWQuicSocket *self, SEL a2, int a3)
{
  __int64 socket4FD; // x2
  DLWQuicSocketDelegate *v5; // x20
  char v6; // w21

  if ( self->stateIndex == a3 )
  {
    self->flags |= 0x402u;
    -[DLWQuicSocket endConnectTimeout](self, "endConnectTimeout");
    socket4FD = (unsigned int)self->socket4FD;
    if ( (_DWORD)socket4FD == -1 )
      socket4FD = (unsigned int)self->socket6FD;
    -[DLWQuicSocket setupReadAndWriteSourcesForNewlyConnectedSocket:](
      self,
      "setupReadAndWriteSourcesForNewlyConnectedSocket:",
      socket4FD);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWQuicSocket delegate](self, "delegate"));
    v6 = objc_opt_respondsToSelector(v5, "tlsSettingsForQuicSocket:");
    objc_release(v5);
    if ( (v6 & 1) != 0 )
    {
      self->flags |= 0x40000u;
      -[DLWQuicSocket setupQuicConnection](self, "setupQuicConnection");
      -[DLWQuicSocket setupTimer](self, "setupTimer");
      -[DLWQuicSocket flushEgress](self, "flushEgress");
    }
    else
    {
      -[DLWQuicSocket didHandshake](self, "didHandshake");
    }
  }
}
