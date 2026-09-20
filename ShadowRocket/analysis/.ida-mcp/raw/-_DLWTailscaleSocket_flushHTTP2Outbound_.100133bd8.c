// -[DLWTailscaleSocket flushHTTP2Outbound] @ 0x100133bd8
void __cdecl -[DLWTailscaleSocket flushHTTP2Outbound](DLWTailscaleSocket *self, SEL a2)
{
  nghttp2_session *h2Session; // x0
  __int64 v4; // x0
  __int64 v5; // x20
  unsigned __int64 h2SessionCallDepth; // x8
  DLWLogger *v7; // x21
  __int64 v8; // [xsp+8h] [xbp-38h] BYREF

  h2Session = self->_h2Session;
  if ( h2Session )
  {
    while ( 1 )
    {
      v8 = 0;
      ++self->_h2SessionCallDepth;
      v4 = nghttp2_session_mem_send2((__int64)h2Session, &v8);
      v5 = v4;
      h2SessionCallDepth = self->_h2SessionCallDepth;
      if ( h2SessionCallDepth )
        self->_h2SessionCallDepth = h2SessionCallDepth - 1;
      if ( self->_pendingCloseAfterH2 )
      {
LABEL_10:
        -[DLWTailscaleSocket flushPendingHTTP2Close](self, "flushPendingHTTP2Close");
        return;
      }
      if ( v4 < 0 )
        break;
      if ( !v4 )
        return;
      -[DLWTailscaleSocket sendControlPlaintext:length:](self, "sendControlPlaintext:length:", v8, v4);
      if ( self->_pendingCloseAfterH2 )
        goto LABEL_10;
      h2Session = self->_h2Session;
      if ( !h2Session )
        return;
    }
    if ( byte_100804E10 == 1 )
    {
      v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v7,
        "log:format:",
        0,
        CFSTR("tailscale: nghttp2_session_mem_send2 failed: %s"),
        nghttp2_strerror(v5));
      objc_release(v7);
    }
    -[DLWTailscaleSocket closeWithReason:](self, "closeWithReason:", CFSTR("nghttp2 send failed"));
  }
}
