// -[DLWV2raySession quicSocket:didReadData:withTag:] @ 0x100143268 size=0x90
void __cdecl -[DLWV2raySession quicSocket:didReadData:withTag:](
        DLWV2raySession *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  id v6; // x19
  id v7; // x21

  v6 = objc_retain(a4);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession backend](self, "backend"));
  objc_release(v7);
  if ( v7 )
  {
    if ( objc_msgSend(v6, "length") )
      -[DLWV2raySession backendReadData:](self, "backendReadData:", v6);
  }
  else
  {
    -[DLWV2raySession parseMuxBuffer:length:](
      self,
      "parseMuxBuffer:length:",
      objc_msgSend(objc_retainAutorelease(v6), "bytes"),
      objc_msgSend(v6, "length"));
  }
  objc_release(v6);
}