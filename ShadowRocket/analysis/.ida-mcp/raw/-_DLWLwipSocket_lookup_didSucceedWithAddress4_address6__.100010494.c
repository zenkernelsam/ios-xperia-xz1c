// -[DLWLwipSocket lookup:didSucceedWithAddress4:address6:] @ 0x100010494
void __cdecl -[DLWLwipSocket lookup:didSucceedWithAddress4:address6:](
        DLWLwipSocket *self,
        SEL a2,
        int a3,
        id a4,
        id a5)
{
  void *v5; // x29
  void *v6; // x30
  unsigned __int8 v8; // w21
  id v9; // x20
  id v10[7]; // [xsp+8h] [xbp-38h] BYREF

  if ( self->stateIndex == a3 )
  {
    v10[5] = v5;
    v10[6] = v6;
    v10[0] = 0;
    v8 = -[DLWLwipSocket connectWithAddress4:address6:error:](self, "connectWithAddress4:address6:error:", a4, a5, v10);
    v9 = objc_retain(v10[0]);
    if ( (v8 & 1) == 0 )
      -[DLWLwipSocket closeWithError:](self, "closeWithError:", v9);
    objc_release(v9);
  }
}
