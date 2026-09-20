// -[DLWLwipSocket lookup:didFail:] @ 0x10001050c
void __cdecl -[DLWLwipSocket lookup:didFail:](DLWLwipSocket *self, SEL a2, int a3, id a4)
{
  id v5; // x20

  if ( self->stateIndex == a3 )
  {
    v5 = objc_retain(a4);
    -[DLWLwipSocket endConnectTimeout](self, "endConnectTimeout");
    -[DLWLwipSocket closeWithError:](self, "closeWithError:", v5);
    objc_release(v5);
  }
}
