// -[DLWMuxConnection writeData:] @ 0x100019854
void __cdecl -[DLWMuxConnection writeData:](DLWMuxConnection *self, SEL a2, id a3)
{
  id v4; // x19
  id WeakRetained; // x21
  id v6; // x21
  unsigned int v7; // w22

  v4 = objc_retain(a3);
  WeakRetained = objc_loadWeakRetained((id *)&self->_sessionDelegate);
  objc_release(WeakRetained);
  if ( WeakRetained )
  {
    v6 = objc_loadWeakRetained((id *)&self->_sessionDelegate);
    v7 = -[DLWMuxConnection number](self, "number");
    -[DLWMuxConnection setNumber:](self, "setNumber:", v7 + 1);
    objc_msgSend(v6, "muxConnection:didReadData:number:", self, v4, v7);
    objc_release(v6);
  }
  objc_release(v4);
}
