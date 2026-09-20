// -[DLWMuxSocket lookup:didSucceedWithAddress:] @ 0x10004ddf0
void __cdecl -[DLWMuxSocket lookup:didSucceedWithAddress:](DLWMuxSocket *self, SEL a2, int a3, id a4)
{
  void *v4; // x29
  void *v5; // x30
  unsigned __int8 v7; // w21
  id v8; // x20
  id v9[7]; // [xsp+8h] [xbp-38h] BYREF

  if ( self->stateIndex == a3 )
  {
    v9[5] = v4;
    v9[6] = v5;
    v9[0] = 0;
    v7 = -[DLWMuxSocket connectWithAddress:error:](self, "connectWithAddress:error:", a4, v9);
    v8 = objc_retain(v9[0]);
    if ( (v7 & 1) == 0 )
      -[DLWMuxSocket closeWithError:](self, "closeWithError:", v8);
    objc_release(v8);
  }
}
