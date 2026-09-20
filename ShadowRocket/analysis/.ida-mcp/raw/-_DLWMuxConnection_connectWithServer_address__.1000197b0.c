// -[DLWMuxConnection connectWithServer:address:] @ 0x1000197b0
void __cdecl -[DLWMuxConnection connectWithServer:address:](DLWMuxConnection *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  NSString *v8; // x0
  NSString *sessionId; // x8
  id WeakRetained; // x22
  id v11; // x22

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "uuid"));
  sessionId = self->_sessionId;
  self->_sessionId = v8;
  objc_release(sessionId);
  WeakRetained = objc_loadWeakRetained((id *)&self->_sessionDelegate);
  objc_release(WeakRetained);
  if ( WeakRetained )
  {
    v11 = objc_loadWeakRetained((id *)&self->_sessionDelegate);
    objc_msgSend(v11, "muxConnection:didReadAddress:server:", self, v7, v6);
    objc_release(v11);
  }
  objc_release(v7);
  objc_release(v6);
}
