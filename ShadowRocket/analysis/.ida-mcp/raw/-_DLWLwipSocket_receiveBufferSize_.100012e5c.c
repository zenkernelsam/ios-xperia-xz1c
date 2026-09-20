// -[DLWLwipSocket receiveBufferSize] @ 0x100012e5c
unsigned __int64 __cdecl -[DLWLwipSocket receiveBufferSize](DLWLwipSocket *self, SEL a2)
{
  unsigned __int64 incomingBytesAvailable; // x19

  incomingBytesAvailable = self->incomingBytesAvailable;
  return -[NSMutableData length](self->tlsPlainBuffer, "length") + incomingBytesAvailable;
}
