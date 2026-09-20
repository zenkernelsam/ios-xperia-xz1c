// -[DLWMuxConnection disconnect] @ 0x100019700
void __cdecl -[DLWMuxConnection disconnect](DLWMuxConnection *self, SEL a2)
{
  DLWLogger *v3; // x20
  id WeakRetained; // x20

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](
      v3,
      "log:format:",
      3,
      CFSTR("mux connection <%@> disconnect stream <%u>"),
      self->_sessionId,
      self->_streamId);
    objc_release(v3);
  }
  objc_storeWeak((id *)&self->_socketDelegate, 0);
  WeakRetained = objc_loadWeakRetained((id *)&self->_sessionDelegate);
  objc_storeWeak((id *)&self->_sessionDelegate, 0);
  if ( WeakRetained )
    objc_msgSend(WeakRetained, "muxConnectionDidDisconnect:withError:", self, 0);
  objc_release(WeakRetained);
}
