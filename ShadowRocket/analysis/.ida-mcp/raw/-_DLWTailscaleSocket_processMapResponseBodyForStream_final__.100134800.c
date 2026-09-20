// -[DLWTailscaleSocket processMapResponseBodyForStream:final:] @ 0x100134800
void __cdecl -[DLWTailscaleSocket processMapResponseBodyForStream:final:](
        DLWTailscaleSocket *self,
        SEL a2,
        $B749BFEE43C7FDF5DE44FCEFD44C3428 *a3,
        bool a4)
{
  id v6; // x0
  id var3; // x8
  unsigned int *v8; // x23
  void *v9; // x0
  __int64 v10; // x22
  DLWLogger *v11; // x20
  const __CFString *v12; // x21
  _BOOL4 v13; // [xsp+Ch] [xbp-54h]

  v13 = a4;
  if ( a3 )
  {
    if ( !a3->var3 )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
      var3 = a3->var3;
      a3->var3 = v6;
      objc_release(var3);
    }
    while ( 1 )
    {
      if ( !objc_msgSend(a3->var3, "length") )
        return;
      v8 = (unsigned int *)objc_msgSend(a3->var3, "bytes");
      v9 = objc_msgSend(a3->var3, "length");
      if ( (unsigned __int64)v9 <= 3 )
      {
        if ( !v13 )
          return;
        if ( byte_100804E10 == 1 )
        {
          v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](v11, "log:format:", 1, CFSTR("tailscale: incomplete map response frame header"));
          v12 = CFSTR("incomplete map response frame header");
          goto LABEL_22;
        }
        v12 = CFSTR("incomplete map response frame header");
        goto LABEL_27;
      }
      v10 = *v8;
      if ( (unsigned int)(v10 - 67108865) >> 26 != 63 )
        break;
      if ( (unsigned __int64)v9 < (unsigned int)(v10 + 4) )
      {
        if ( !v13 )
          return;
        if ( byte_100804E10 == 1 )
        {
          v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](v11, "log:format:", 1, CFSTR("tailscale: incomplete map response frame"));
          v12 = CFSTR("incomplete map response frame");
LABEL_22:
          objc_release(v11);
        }
        else
        {
          v12 = CFSTR("incomplete map response frame");
        }
        goto LABEL_27;
      }
      -[DLWTailscaleSocket handleControlJSONBytes:length:](self, "handleControlJSONBytes:length:", v8 + 1, *v8);
      objc_msgSend(a3->var3, "replaceBytesInRange:withBytes:length:", 0, (unsigned int)(v10 + 4), 0, 0);
      if ( self->_pendingCloseAfterH2
        || !self->_h2Session
        || !self->_sessionStarted
        || self->_pendingResolvedExitMapRequest
        || self->_pendingEndpointMapRequest )
      {
        return;
      }
    }
    if ( byte_100804E10 == 1 )
    {
      v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v11, "log:format:", 0, CFSTR("tailscale: invalid map response frame length %u"), v10);
      v12 = CFSTR("invalid map response frame");
      goto LABEL_22;
    }
    v12 = CFSTR("invalid map response frame");
LABEL_27:
    -[DLWTailscaleSocket closeControlPlaneAndScheduleReconnectWithReason:](
      self,
      "closeControlPlaneAndScheduleReconnectWithReason:",
      v12);
  }
}
