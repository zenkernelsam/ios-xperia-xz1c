// -[DLWMuxConnection didReadData:] @ 0x100019954
void __cdecl -[DLWMuxConnection didReadData:](DLWMuxConnection *self, SEL a2, id a3)
{
  id v4; // x19
  id WeakRetained; // x21
  id v6; // x21

  v4 = objc_retain(a3);
  WeakRetained = objc_loadWeakRetained((id *)&self->_socketDelegate);
  objc_release(WeakRetained);
  if ( WeakRetained )
  {
    v6 = objc_loadWeakRetained((id *)&self->_socketDelegate);
    objc_msgSend(v6, "muxConnection:didReadData:", self, v4);
    objc_release(v6);
  }
  objc_release(v4);
}
