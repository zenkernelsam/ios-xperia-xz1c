// -[DLWQuicSocket reconnect] @ 0x10003db1c
void __cdecl -[DLWQuicSocket reconnect](DLWQuicSocket *self, SEL a2)
{
  NSData *v3; // x0
  int socket4FD; // w8
  NSData *v5; // x20
  NSData *v6; // x21
  NSData *v7; // x22

  v3 = objc_retainAutoreleasedReturnValue(
         +[NSData dataWithBytes:length:](
           &OBJC_CLASS___NSData,
           "dataWithBytes:length:",
           self->path.remote.addr,
           self->path.remote.addrlen));
  socket4FD = self->socket4FD;
  if ( socket4FD == -1 )
    v5 = 0;
  else
    v5 = v3;
  if ( socket4FD == -1 )
    v6 = v3;
  else
    v6 = 0;
  self->flags &= ~1u;
  v7 = objc_retain(v3);
  -[DLWQuicSocket closeWithError:](self, "closeWithError:", 0);
  self->flags |= 1u;
  -[DLWQuicSocket connectWithAddress4:address6:error:](self, "connectWithAddress4:address6:error:", v5, v6, 0);
  objc_release(v7);
  objc_release(v5);
  objc_release(v6);
}
