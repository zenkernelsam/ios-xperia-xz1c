// -[DLWHysteriaSession writeVecs:length:ecn:] @ 0x1001a0ba8 size=0x280
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWHysteriaSession writeVecs:length:ecn:](
        DLWHysteriaSession *self,
        SEL a2,
        iovec *a3,
        int a4,
        unsigned __int8 a5)
{
  bool v6; // w22
  __int64 v7; // x20
  iovec *v8; // x25
  unsigned int flags; // w8
  __int64 v10; // x21
  __int64 v11; // x26
  size_t *p_iov_len; // x27
  DLWLogger *v13; // x23
  NSString *v14; // x24
  __int64 v15; // x10
  __int64 v16; // x22
  size_t *v17; // x23
  DLWDispatchUDPSocket *v18; // x23
  void *v19; // x0
  void *v20; // x24
  DLWNetworkUsage *v21; // x19
  int v22; // w8
  __int128 v26; // [xsp+40h] [xbp-80h] BYREF
  __int128 v27; // [xsp+50h] [xbp-70h]
  __int128 v28; // [xsp+60h] [xbp-60h]

  v27 = 0u;
  v28 = 0u;
  v26 = 0u;
  if ( self->pendingDatagram )
  {
    v6 = 0;
    self->lastError = 35;
    return v6;
  }
  v7 = *(_QWORD *)&a4;
  v8 = a3;
  flags = self->flags;
  if ( (flags & 0x40) != 0 )
  {
    if ( a4 < 1 )
      goto LABEL_17;
    v11 = (unsigned int)a4;
    p_iov_len = &a3->iov_len;
    do
    {
      if ( *p_iov_len > 0xC )
      {
        v15 = *(p_iov_len - 1);
        *(_DWORD *)(v15 + 2) = bswap32(self->sn++);
        *(_WORD *)v15 = 2209;
        *(_DWORD *)(v15 + 6) = 403771392;
        *(_WORD *)(v15 + 10) = 8752;
        *(_BYTE *)(v15 + 12) = 48;
      }
      else if ( byte_100804E10 == 1 )
      {
        v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v14 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](
          v13,
          "log:format:",
          1,
          CFSTR("hysteria session <%@> iov_len too small for padding: %zu < %d"),
          v14,
          *p_iov_len,
          13);
        objc_release(v14);
        objc_release(v13);
      }
      p_iov_len += 2;
      --v11;
    }
    while ( v11 );
    v8 = a3;
    v10 = 13;
    v7 = (unsigned int)a4;
    if ( (self->flags & 0x10) == 0 )
      goto LABEL_17;
    goto LABEL_14;
  }
  v10 = 0;
  if ( (flags & 0x10) != 0 )
  {
LABEL_14:
    if ( (int)v7 >= 1 )
    {
      v16 = (unsigned int)v7;
      v17 = &v8->iov_len;
      do
      {
        -[DLWHysteriaSession obfsBytes:length:encoded:](
          self,
          "obfsBytes:length:encoded:",
          *(v17 - 1) + v10,
          *v17 - v10,
          1);
        v17 += 2;
        --v16;
      }
      while ( v16 );
    }
  }
LABEL_17:
  *(_QWORD *)&v27 = v8;
  DWORD2(v27) = v7;
  v18 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession socket](self, "socket", a3, *(_QWORD *)&a4, a5));
  v19 = -[DLWDispatchUDPSocket sendMessage:](v18, "sendMessage:", &v26);
  v6 = v19 != (void *)-1LL;
  if ( v19 == (void *)-1LL )
  {
    v22 = *__error();
    self->lastError = v22;
    if ( v22 == 55 || v22 == 35 )
      -[DLWHysteriaSession storePendingDatagramWithVectors:count:socket:](
        self,
        "storePendingDatagramWithVectors:count:socket:",
        v8,
        v7,
        v18);
  }
  else
  {
    v20 = v19;
    v21 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage proxyOutBytes:](v21, "proxyOutBytes:", v20);
    objc_release(v21);
  }
  objc_release(v18);
  return v6;
}