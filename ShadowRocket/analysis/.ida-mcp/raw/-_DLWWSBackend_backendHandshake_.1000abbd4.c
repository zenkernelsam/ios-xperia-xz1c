// -[DLWWSBackend backendHandshake] @ 0x1000abbd4 size=0x40
bool __cdecl -[DLWWSBackend backendHandshake](DLWWSBackend *self, SEL a2)
{
  if ( -[DLWWSBackend headerSent](self, "headerSent") )
    return -[DLWWSBackend headerReceived](self, "headerReceived");
  -[DLWWSBackend websocketWriteHandshake](self, "websocketWriteHandshake");
  return 0;
}