// -[DLWMuxSocket doWriteData] @ 0x1000509d4
void __cdecl -[DLWMuxSocket doWriteData](DLWMuxSocket *self, SEL a2)
{
  GCDAsyncWritePacket *currentWrite; // x8
  DLWMuxConnection *connection; // x0

  currentWrite = self->currentWrite;
  if ( currentWrite )
  {
    if ( (self->flags & 0x10) == 0 )
    {
      connection = self->connection;
      if ( connection )
      {
        if ( self->bytesToAck )
        {
          -[DLWMuxConnection didAckWithLength:](connection, "didAckWithLength:");
          self->bytesToAck = 0;
          connection = self->connection;
          currentWrite = self->currentWrite;
        }
        -[DLWMuxConnection writeData:](connection, "writeData:", currentWrite->buffer);
      }
    }
  }
}
