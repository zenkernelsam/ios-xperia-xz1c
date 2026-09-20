// -[DLWHysteriaSession storePendingDatagramWithVectors:count:socket:] @ 0x10019de04 size=0xfc
void __cdecl -[DLWHysteriaSession storePendingDatagramWithVectors:count:socket:](
        DLWHysteriaSession *self,
        SEL a2,
        iovec *a3,
        int a4,
        id a5)
{
  id v8; // x19
  __int64 v9; // x24
  unsigned __int64 v10; // x2
  size_t *p_iov_len; // x8
  __int64 v12; // x9
  size_t v13; // t1
  NSMutableData *v14; // x23
  size_t *v15; // x21
  NSData *v16; // x0
  NSData *pendingDatagram; // x8

  v8 = objc_retain(a5);
  v9 = (unsigned int)a4;
  if ( a4 < 1 )
  {
    v10 = 0;
  }
  else
  {
    v10 = 0;
    p_iov_len = &a3->iov_len;
    v12 = (unsigned int)a4;
    do
    {
      v13 = *p_iov_len;
      p_iov_len += 2;
      v10 += v13;
      --v12;
    }
    while ( v12 );
    if ( v10 > 0x5C9 )
    {
      self->lastError = 40;
      goto LABEL_11;
    }
  }
  v14 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", v10));
  if ( a4 >= 1 )
  {
    v15 = &a3->iov_len;
    do
    {
      -[NSMutableData appendBytes:length:](v14, "appendBytes:length:", *(v15 - 1), *v15);
      v15 += 2;
      --v9;
    }
    while ( v9 );
  }
  v16 = (NSData *)-[NSMutableData copy](v14, "copy");
  pendingDatagram = self->pendingDatagram;
  self->pendingDatagram = v16;
  objc_release(pendingDatagram);
  -[DLWHysteriaSession waitForWritableSocket:](self, "waitForWritableSocket:", v8);
  objc_release(v14);
LABEL_11:
  objc_release(v8);
}