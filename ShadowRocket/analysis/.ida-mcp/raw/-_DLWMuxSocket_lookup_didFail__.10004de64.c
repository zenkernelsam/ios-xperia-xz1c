// -[DLWMuxSocket lookup:didFail:] @ 0x10004de64
void __cdecl -[DLWMuxSocket lookup:didFail:](DLWMuxSocket *self, SEL a2, int a3, id a4)
{
  id v5; // x20

  if ( self->stateIndex == a3 )
  {
    v5 = objc_retain(a4);
    -[DLWMuxSocket endConnectTimeout](self, "endConnectTimeout");
    -[DLWMuxSocket closeWithError:](self, "closeWithError:", v5);
    objc_release(v5);
  }
}
