// -[GCDSSLSession session] @ 0x100232128 size=0x7c
ssl_session_st *__cdecl -[GCDSSLSession session](GCDSSLSession *self, SEL a2)
{
  unsigned __int64 v3; // x20
  __int64 v4; // x21

  if ( !self->_session )
    return 0;
  v3 = time(0);
  v4 = sub_1003653A4(self->_session);
  if ( v4 + (unsigned __int64)(unsigned int)sub_10036538C(self->_session) >= v3 )
  {
    sub_10035A478(self->_session);
    return self->_session;
  }
  else
  {
    -[GCDSSLSession invalidate](self, "invalidate");
    return 0;
  }
}