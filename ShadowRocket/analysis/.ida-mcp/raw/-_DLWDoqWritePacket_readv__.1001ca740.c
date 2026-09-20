// -[DLWDoqWritePacket readv:] @ 0x1001ca740
ngtcp2_vec *__cdecl -[DLWDoqWritePacket readv:](DLWDoqWritePacket *self, SEL a2, unsigned __int64 *a3)
{
  unsigned __int64 bytesDone; // x21
  unsigned __int64 v6; // x22
  char *v7; // x23

  bytesDone = self->bytesDone;
  if ( self->prefix )
  {
    if ( bytesDone > 3 )
    {
      v6 = 0;
      bytesDone -= 2LL;
    }
    else
    {
      self->iov[0].base = (char *)&self->prefixBytes[bytesDone];
      self->iov[0].len = 4 - bytesDone;
      v6 = 1;
      bytesDone = 2;
    }
  }
  else
  {
    v6 = 0;
  }
  if ( -[NSData length](self->buffer, "length") > bytesDone )
  {
    v7 = (char *)self + 16 * v6;
    *((_QWORD *)v7 + 4) = (char *)-[NSData bytes](self->buffer, "bytes") + bytesDone;
    *((_QWORD *)v7 + 5) = (char *)-[NSData length](self->buffer, "length") - bytesDone;
    ++v6;
  }
  *a3 = v6;
  return self->iov;
}
