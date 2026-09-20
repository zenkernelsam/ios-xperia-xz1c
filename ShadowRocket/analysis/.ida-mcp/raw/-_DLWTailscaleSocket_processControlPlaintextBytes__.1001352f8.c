// -[DLWTailscaleSocket processControlPlaintextBytes:] @ 0x1001352f8
void __cdecl -[DLWTailscaleSocket processControlPlaintextBytes:](DLWTailscaleSocket *self, SEL a2, id a3)
{
  id v4; // x19
  char *v5; // x0
  unsigned int v7; // w22
  nghttp2_session *h2Session; // x21
  __int64 v9; // x0
  __int64 v10; // x21
  unsigned __int64 h2SessionCallDepth; // x8
  DLWLogger *v12; // x22

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
  {
    -[NSMutableData appendData:](self->_controlPlaintextBuffer, "appendData:", v4);
    if ( !self->_earlyPayloadHandled )
    {
      if ( -[NSMutableData length](self->_controlPlaintextBuffer, "length") < 9 )
        goto LABEL_21;
      v5 = (char *)-[NSMutableData bytes](self->_controlPlaintextBuffer, "bytes");
      if ( *(_DWORD *)v5 == 1426063359 && v5[4] == 83 )
      {
        v7 = bswap32(*(_DWORD *)(v5 + 5));
        if ( -[NSMutableData length](self->_controlPlaintextBuffer, "length") < v7 + 9 )
          goto LABEL_21;
        -[NSMutableData replaceBytesInRange:withBytes:length:](
          self->_controlPlaintextBuffer,
          "replaceBytesInRange:withBytes:length:",
          0);
      }
      self->_earlyPayloadHandled = 1;
    }
    if ( -[NSMutableData length](self->_controlPlaintextBuffer, "length") )
    {
      while ( 1 )
      {
        h2Session = self->_h2Session;
        if ( !h2Session )
          break;
        ++self->_h2SessionCallDepth;
        v9 = nghttp2_session_mem_recv2(
               (__int64)h2Session,
               (char *)-[NSMutableData bytes](self->_controlPlaintextBuffer, "bytes"),
               -[NSMutableData length](self->_controlPlaintextBuffer, "length"));
        v10 = v9;
        h2SessionCallDepth = self->_h2SessionCallDepth;
        if ( h2SessionCallDepth )
          self->_h2SessionCallDepth = h2SessionCallDepth - 1;
        if ( self->_pendingCloseAfterH2 )
        {
          -[DLWTailscaleSocket flushPendingHTTP2Close](self, "flushPendingHTTP2Close");
          goto LABEL_21;
        }
        if ( v9 < 0 )
        {
          if ( byte_100804E10 == 1 )
          {
            v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            -[DLWLogger log:format:](
              v12,
              "log:format:",
              0,
              CFSTR("tailscale: nghttp2_session_mem_recv2 failed: %s"),
              nghttp2_strerror(v10));
            objc_release(v12);
          }
          -[DLWTailscaleSocket closeWithReason:](self, "closeWithReason:", CFSTR("control HTTP/2 receive failed"));
          goto LABEL_21;
        }
        if ( v9 )
        {
          -[NSMutableData replaceBytesInRange:withBytes:length:](
            self->_controlPlaintextBuffer,
            "replaceBytesInRange:withBytes:length:",
            0,
            v9,
            0,
            0);
          if ( -[NSMutableData length](self->_controlPlaintextBuffer, "length") )
            continue;
        }
        break;
      }
    }
    -[DLWTailscaleSocket flushHTTP2Outbound](self, "flushHTTP2Outbound");
  }
LABEL_21:
  objc_release(v4);
}
