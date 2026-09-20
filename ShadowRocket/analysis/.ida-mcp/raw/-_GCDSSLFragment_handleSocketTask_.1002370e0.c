// -[GCDSSLFragment handleSocketTask] @ 0x1002370e0
void __cdecl -[GCDSSLFragment handleSocketTask](GCDSSLFragment *self, SEL a2)
{
  unsigned int v3; // w0

  v3 = -[GCDSSLFragment state](self, "state");
  switch ( v3 )
  {
    case 3u:
      -[GCDAsyncSocket ssl_continueSSLHandshake](self->_socket, "ssl_continueSSLHandshake");
      break;
    case 2u:
      -[GCDAsyncSocket maybeDequeueWrite](self->_socket, "maybeDequeueWrite");
      break;
    case 1u:
      -[GCDAsyncSocket resumeWriteSource](self->_socket, "resumeWriteSource");
      break;
  }
}
