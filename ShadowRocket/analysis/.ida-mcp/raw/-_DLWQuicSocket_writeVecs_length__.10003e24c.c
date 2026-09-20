// -[DLWQuicSocket writeVecs:length:] @ 0x10003e24c
bool __cdecl -[DLWQuicSocket writeVecs:length:](DLWQuicSocket *self, SEL a2, iovec *a3, int a4)
{
  bool v7; // cc
  __int64 v8; // x22
  iovec *v9; // x23
  void *iov_base; // t1
  int socket4FD; // w0
  ssize_t v12; // x20
  msghdr v14; // [xsp+0h] [xbp-60h] BYREF

  memset(&v14, 0, sizeof(v14));
  if ( self->obfs )
    v7 = a4 < 1;
  else
    v7 = 1;
  if ( !v7 )
  {
    v8 = (unsigned int)a4;
    v9 = a3;
    do
    {
      iov_base = v9->iov_base;
      ++v9;
      -[DLWMkcpObfs serializeBytes:](
        self->obfs,
        "serializeBytes:",
        iov_base,
        *(_OWORD *)&v14.msg_name,
        *(_OWORD *)&v14.msg_iov,
        v14.msg_control,
        *(_QWORD *)&v14.msg_controllen);
      --v8;
    }
    while ( v8 );
  }
  v14.msg_iov = a3;
  v14.msg_iovlen = a4;
  socket4FD = self->socket4FD;
  if ( socket4FD == -1 )
    socket4FD = self->socket6FD;
  v12 = sendmsg(socket4FD, &v14, 128);
  if ( v12 == -1 )
    self->lastError = *__error();
  return v12 != -1;
}
