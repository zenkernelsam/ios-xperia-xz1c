// -[GCDAsyncUdpSocket connectWithAddress4:error:] @ 0x100229234
bool __cdecl -[GCDAsyncUdpSocket connectWithAddress4:error:](GCDAsyncUdpSocket *self, SEL a2, id a3, id *a4)
{
  id v7; // x0
  const sockaddr *v8; // x0
  int v9; // w21

  v7 = objc_retainAutorelease(a3);
  v8 = (const sockaddr *)objc_msgSend(a3, "bytes");
  v9 = connect(self->socket4FD, v8, v8->sa_len);
  if ( v9 )
  {
    if ( a4 )
      *a4 = objc_autorelease(
              objc_retainAutoreleasedReturnValue(
                -[GCDAsyncUdpSocket errnoErrorWithReason:](
                  self,
                  "errnoErrorWithReason:",
                  CFSTR("Error in connect() function"))));
  }
  else
  {
    -[GCDAsyncUdpSocket closeSocket6](self, "closeSocket6");
    self->flags |= 0x80u;
  }
  return v9 == 0;
}
