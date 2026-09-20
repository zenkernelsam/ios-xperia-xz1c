// -[DLWKcpSession sendPendingPackets] @ 0x10016e680 size=0x210
void __cdecl -[DLWKcpSession sendPendingPackets](DLWKcpSession *self, SEL a2)
{
  unsigned __int64 v3; // x24
  id v4; // x19
  ssize_t v5; // x21
  id v6; // x0
  DLWNetworkUsage *v7; // x22
  int v9; // w0
  NSString *v10; // x21

  if ( -[GCDLinkedListQueue count](self->pendingPackets, "count") )
  {
    v3 = 0;
    while ( 1 )
    {
      v4 = objc_retainAutoreleasedReturnValue(-[GCDLinkedListQueue firstObject](self->pendingPackets, "firstObject"));
      v5 = send(
             self->socketFD,
             objc_msgSend(objc_retainAutorelease(v4), "bytes"),
             (size_t)objc_msgSend(v4, "length"),
             0);
      if ( (void *)v5 != objc_msgSend(v4, "length") )
        break;
      v6 = objc_unsafeClaimAutoreleasedReturnValue(-[GCDLinkedListQueue popObject](self->pendingPackets, "popObject"));
      self->pendingBytes -= (unsigned __int64)objc_msgSend(v4, "length");
      v7 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
      -[DLWNetworkUsage proxyOutBytes:](v7, "proxyOutBytes:", v5);
      objc_release(v7);
      objc_release(v4);
      if ( -[GCDLinkedListQueue count](self->pendingPackets, "count") )
      {
        if ( v3++ < 0x1F )
          continue;
      }
      goto LABEL_7;
    }
    if ( v5 < 0 )
    {
      v9 = *__error();
      if ( v9 == 55 )
      {
        -[DLWKcpSession schedulePendingRetry](self, "schedulePendingRetry");
        goto LABEL_12;
      }
      if ( v9 == 35 )
      {
        -[DLWKcpSession waitForSocketWritable](self, "waitForSocketWritable");
        goto LABEL_12;
      }
    }
    else
    {
      v9 = 40;
    }
    v10 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("pending send error => %s"),
              strerror(v9)));
    -[DLWKcpSession closeWithReason:](self, "closeWithReason:", v10);
    objc_release(v10);
LABEL_12:
    objc_release(v4);
    return;
  }
LABEL_7:
  if ( -[GCDLinkedListQueue count](self->pendingPackets, "count") )
    -[DLWKcpSession schedulePendingRetry](self, "schedulePendingRetry");
  else
    self->flags &= ~0x80u;
}