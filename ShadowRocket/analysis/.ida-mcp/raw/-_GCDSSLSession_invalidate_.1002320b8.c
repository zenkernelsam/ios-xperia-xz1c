// -[GCDSSLSession invalidate] @ 0x1002320b8 size=0x2c
void __cdecl -[GCDSSLSession invalidate](GCDSSLSession *self, SEL a2)
{
  ssl_session_st *session; // x0

  session = self->_session;
  if ( session )
  {
    sub_100365228(session, a2);
    self->_session = 0;
  }
}