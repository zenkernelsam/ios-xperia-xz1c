// -[DLWServer supportsFinalRelay] @ 0x1000667a0
bool __cdecl -[DLWServer supportsFinalRelay](DLWServer *self, SEL a2)
{
  _BOOL4 v3; // w0

  v3 = -[DLWServer supportsRelay](self, "supportsRelay");
  if ( v3 )
  {
    if ( -[DLWServer uot](self, "uot") || !-[DLWServer supportsPlugin](self, "supportsPlugin") )
      LOBYTE(v3) = 1;
    else
      LOBYTE(v3) = -[DLWServer hasOtherPluginAddress](self, "hasOtherPluginAddress");
  }
  return v3;
}
