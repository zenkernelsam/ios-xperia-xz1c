// -[GCDAsyncSocket lookup:didFail:] @ 0x1002147cc
void __cdecl -[GCDAsyncSocket lookup:didFail:](GCDAsyncSocket *self, SEL a2, int a3, id a4)
{
  id v5; // x20

  if ( self->stateIndex == a3 )
  {
    v5 = objc_retain(a4);
    -[GCDAsyncSocket endConnectTimeout](self, "endConnectTimeout");
    -[GCDAsyncSocket closeWithError:](self, "closeWithError:", v5);
    objc_release(v5);
  }
}
