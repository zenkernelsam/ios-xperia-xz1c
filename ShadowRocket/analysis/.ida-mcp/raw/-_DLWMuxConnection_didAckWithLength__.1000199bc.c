// -[DLWMuxConnection didAckWithLength:] @ 0x1000199bc
void __cdecl -[DLWMuxConnection didAckWithLength:](DLWMuxConnection *self, SEL a2, unsigned __int64 a3)
{
  id WeakRetained; // x21
  id v6; // x21

  WeakRetained = objc_loadWeakRetained((id *)&self->_sessionDelegate);
  objc_release(WeakRetained);
  if ( WeakRetained )
  {
    v6 = objc_loadWeakRetained((id *)&self->_sessionDelegate);
    objc_msgSend(v6, "muxConnection:didAckWithLength:", self, a3);
    objc_release(v6);
  }
}
