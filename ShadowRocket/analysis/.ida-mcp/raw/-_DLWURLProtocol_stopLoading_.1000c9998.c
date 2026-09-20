// -[DLWURLProtocol stopLoading] @ 0x1000c9998
void __cdecl -[DLWURLProtocol stopLoading](DLWURLProtocol *self, SEL a2)
{
  OS_nw_connection *v3; // x19
  OS_dispatch_source *timeoutSource; // x0
  OS_dispatch_source *v5; // x0

  v3 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol connection](self, "connection"));
  -[DLWURLProtocol setConnection:](self, "setConnection:", 0);
  if ( v3 )
    nw_connection_cancel((nw_connection_t)v3);
  timeoutSource = self->_timeoutSource;
  if ( timeoutSource )
  {
    dispatch_source_cancel((dispatch_source_t)timeoutSource);
    v5 = self->_timeoutSource;
    self->_timeoutSource = 0;
    objc_release(v5);
  }
  objc_release(v3);
}
