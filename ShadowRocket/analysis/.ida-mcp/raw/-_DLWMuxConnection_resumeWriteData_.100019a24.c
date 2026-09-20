// -[DLWMuxConnection resumeWriteData] @ 0x100019a24
void __cdecl -[DLWMuxConnection resumeWriteData](DLWMuxConnection *self, SEL a2)
{
  id WeakRetained; // x20
  id v4; // x20

  WeakRetained = objc_loadWeakRetained((id *)&self->_socketDelegate);
  objc_release(WeakRetained);
  if ( WeakRetained )
  {
    v4 = objc_loadWeakRetained((id *)&self->_socketDelegate);
    objc_msgSend(v4, "muxConnectionDidWriteData:", self);
    objc_release(v4);
  }
}
