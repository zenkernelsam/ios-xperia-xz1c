// -[GCDAsyncSocket ssl_shouldTrustPeer:stateIndex:] @ 0x10022103c
void __cdecl -[GCDAsyncSocket ssl_shouldTrustPeer:stateIndex:](GCDAsyncSocket *self, SEL a2, bool a3, int a4)
{
  id v5; // x20

  if ( self->stateIndex == a4 )
  {
    self->stateIndex = a4 + 1;
    if ( a3 )
    {
      -[GCDAsyncSocket ssl_continueSSLHandshake](self, "ssl_continueSSLHandshake");
    }
    else
    {
      v5 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket sslError:](self, "sslError:", 4294957471LL));
      -[GCDAsyncSocket closeWithError:](self, "closeWithError:", v5);
      objc_release(v5);
    }
  }
}
