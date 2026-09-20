// -[DLWQuicSocket notifyDidAdjustWindow] @ 0x10003dbc0
void __cdecl -[DLWQuicSocket notifyDidAdjustWindow](DLWQuicSocket *self, SEL a2)
{
  GCDAsyncWritePacket *currentWrite; // x0
  unsigned __int64 v4; // x20

  currentWrite = self->currentWrite;
  if ( !currentWrite
    || (v4 = -[GCDAsyncWritePacket availableBytes](currentWrite, "availableBytes"),
        ngtcp2_conn_get_cwnd_left(self->conn) >= v4) )
  {
    self->flags &= ~0x100000u;
    -[DLWQuicSocket resumeWriteSource](self, "resumeWriteSource");
  }
}
