// -[DLWQuicSocket lookup:didFail:] @ 0x100040050
void __cdecl -[DLWQuicSocket lookup:didFail:](DLWQuicSocket *self, SEL a2, int a3, id a4)
{
  id v5; // x20

  if ( self->stateIndex == a3 )
  {
    v5 = objc_retain(a4);
    -[DLWQuicSocket endConnectTimeout](self, "endConnectTimeout");
    -[DLWQuicSocket closeWithError:](self, "closeWithError:", v5);
    objc_release(v5);
  }
}
