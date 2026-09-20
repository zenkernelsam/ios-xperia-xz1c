// -[DLWDoqSocket doWriteData] @ 0x1001ce004 size=0x230
void __cdecl -[DLWDoqSocket doWriteData](DLWDoqSocket *self, SEL a2)
{
  unsigned __int64 v3; // x0
  unsigned int flags; // w8
  unsigned __int64 v5; // x20
  int lastError; // w0
  NSString *v7; // x20
  __int64 v8; // x0
  unsigned __int64 v9; // x0
  unsigned __int64 v10; // x21
  OS_dispatch_queue *v11; // x0
  OS_dispatch_queue *v12; // x20
  _QWORD *v13; // x1
  DLWDoqWritePacket *currentWrite; // x0
  _QWORD block[5]; // [xsp+10h] [xbp-80h] BYREF
  _QWORD v16[5]; // [xsp+38h] [xbp-58h] BYREF

  v3 = -[DLWDoqWritePacket availableBytes](self->currentWrite, "availableBytes");
  flags = self->flags;
  if ( !self->currentWrite )
  {
    if ( (flags & 8) == 0 )
      return;
    goto LABEL_5;
  }
  if ( (flags & 8) == 0 )
  {
    -[DLWDoqSocket resumeWriteSource](self, "resumeWriteSource");
    return;
  }
  v5 = v3;
  if ( (flags & 0x40) != 0 )
  {
    if ( !-[DLWDoqSocket sendHTTP3Query](self, "sendHTTP3Query") )
      goto LABEL_8;
  }
  else if ( !-[DLWDoqSocket sendQuicQuery](self, "sendQuicQuery") )
  {
LABEL_8:
    lastError = self->lastError;
    if ( !lastError )
      return;
    v7 = objc_retainAutoreleasedReturnValue(
           +[NSString stringWithFormat:](
             &OBJC_CLASS___NSString,
             "stringWithFormat:",
             CFSTR("sendmsg returned error: %s"),
             strerror(lastError)));
    self->lastError = 0;
    goto LABEL_17;
  }
  v8 = (unsigned int)self->lastError;
  if ( (v8 & 0x80000000) != 0 )
  {
    v7 = objc_retainAutoreleasedReturnValue(
           +[NSString stringWithFormat:](
             &OBJC_CLASS___NSString,
             "stringWithFormat:",
             CFSTR("ngtcp2_conn_writev_stream returned error: %s"),
             ngtcp2_strerror(v8)));
LABEL_17:
    -[DLWDoqSocket closeWithReason:](self, "closeWithReason:", v7);
    objc_release(v7);
    return;
  }
  v9 = -[DLWDoqWritePacket availableBytes](self->currentWrite, "availableBytes");
  if ( !v9 )
  {
    currentWrite = self->currentWrite;
    self->currentWrite = 0;
    objc_release(currentWrite);
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
    v12 = v11;
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1001CE23C;
    block[3] = &unk_100718448;
    block[4] = self;
    v13 = block;
    goto LABEL_19;
  }
  v10 = v9;
  -[DLWDoqSocket updateFlushTimer](self, "updateFlushTimer");
  if ( (self->flags & 8) == 0 || v10 >= v5 )
  {
LABEL_5:
    -[DLWDoqSocket suspendWriteSource](self, "suspendWriteSource");
    return;
  }
  v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
  v12 = v11;
  v16[0] = _NSConcreteStackBlock;
  v16[1] = 3254779904LL;
  v16[2] = sub_1001CE234;
  v16[3] = &unk_100718448;
  v16[4] = self;
  v13 = v16;
LABEL_19:
  dispatch_async((dispatch_queue_t)v11, v13);
  objc_release(v12);
}