// -[DLWHysteriaSession retryPendingDatagram] @ 0x10019df00 size=0x248
bool __cdecl -[DLWHysteriaSession retryPendingDatagram](DLWHysteriaSession *self, SEL a2)
{
  DLWDispatchUDPSocket *v3; // x19
  NSData *v4; // x20
  void *v5; // x0
  void *v6; // x22
  bool v7; // w21
  int v8; // w22
  DLWLogger *v9; // x23
  NSString *v10; // x24
  NSData *v11; // x0
  NSData *pendingDatagram; // x0
  NSString *v13; // x22
  __int128 v15; // [xsp+10h] [xbp-70h] BYREF
  _QWORD *v16; // [xsp+20h] [xbp-60h]
  __int64 v17; // [xsp+28h] [xbp-58h]
  __int128 v18; // [xsp+30h] [xbp-50h]
  _QWORD v19[2]; // [xsp+40h] [xbp-40h] BYREF

  if ( self->pendingDatagram )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession socket](self, "socket"));
    if ( !-[DLWDispatchUDPSocket canAcceptBytes](v3, "canAcceptBytes") )
    {
      -[DLWDispatchUDPSocket resumeWriteSource](v3, "resumeWriteSource");
      -[DLWHysteriaSession updateFlushTimer](self, "updateFlushTimer");
      v7 = 0;
LABEL_18:
      objc_release(v3);
      return v7;
    }
    v4 = objc_retain(self->pendingDatagram);
    v19[0] = -[NSData bytes](objc_retainAutorelease(v4), "bytes");
    v19[1] = -[NSData length](v4, "length");
    v18 = 0u;
    v15 = 0u;
    v16 = v19;
    v17 = 1;
    v5 = -[DLWDispatchUDPSocket sendMessage:](v3, "sendMessage:", &v15);
    if ( v5 == (void *)-1LL )
    {
      v8 = *__error();
      if ( v8 == 55 || v8 == 35 )
      {
        if ( byte_100804E10 == 1 )
        {
          v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
          -[DLWLogger log:format:](
            v9,
            "log:format:",
            3,
            CFSTR("hysteria session <%@> retry pending datagram blocked => %s"),
            v10,
            strerror(v8));
          objc_release(v10);
          objc_release(v9);
        }
        self->lastError = 0;
        -[DLWHysteriaSession waitForWritableSocket:](self, "waitForWritableSocket:", v3);
      }
      else
      {
        pendingDatagram = self->pendingDatagram;
        self->pendingDatagram = 0;
        objc_release(pendingDatagram);
        self->lastError = 0;
        v13 = objc_retainAutoreleasedReturnValue(
                +[NSString stringWithFormat:](
                  &OBJC_CLASS___NSString,
                  "stringWithFormat:",
                  CFSTR("retry sendmsg error => %s"),
                  strerror(v8)));
        -[DLWHysteriaSession closeWithReason:](self, "closeWithReason:", v13);
        objc_release(v13);
      }
    }
    else
    {
      v6 = v5;
      if ( v5 == (void *)-[NSData length](v4, "length") )
      {
        -[DLWHysteriaSession didSendPendingDatagramWithLength:](self, "didSendPendingDatagramWithLength:", v6);
        if ( self->conn )
        {
          v7 = self->pendingDatagram == 0;
LABEL_17:
          objc_release(v4);
          goto LABEL_18;
        }
      }
      else
      {
        v11 = self->pendingDatagram;
        self->pendingDatagram = 0;
        objc_release(v11);
        -[DLWHysteriaSession closeWithReason:](
          self,
          "closeWithReason:",
          CFSTR("retry sendmsg returned a partial UDP datagram"));
      }
    }
    v7 = 0;
    goto LABEL_17;
  }
  return 1;
}