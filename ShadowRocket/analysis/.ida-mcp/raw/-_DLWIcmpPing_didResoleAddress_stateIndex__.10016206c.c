// -[DLWIcmpPing didResoleAddress:stateIndex:] @ 0x10016206c
void __cdecl -[DLWIcmpPing didResoleAddress:stateIndex:](DLWIcmpPing *self, SEL a2, id a3, int a4)
{
  id v6; // x0
  void *v7; // x19
  void *v8; // x21

  v6 = objc_retain(a3);
  v7 = v6;
  if ( self->stateIndex == a4 )
  {
    if ( v6 )
    {
      v8 = objc_msgSend(v6, "copy");
      -[DLWIcmpPing setAddress:](self, "setAddress:", v8);
      objc_release(v8);
      -[DLWIcmpPing sendIcmpPacket](self, "sendIcmpPacket");
    }
    else
    {
      -[DLWIcmpPing notifyWithSuccess:](self, "notifyWithSuccess:", 0);
    }
  }
  objc_release(v7);
}
