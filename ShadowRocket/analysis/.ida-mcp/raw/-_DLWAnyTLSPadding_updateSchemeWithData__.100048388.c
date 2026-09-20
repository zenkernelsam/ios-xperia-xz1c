// -[DLWAnyTLSPadding updateSchemeWithData:] @ 0x100048388
bool __cdecl -[DLWAnyTLSPadding updateSchemeWithData:](DLWAnyTLSPadding *self, SEL a2, id a3)
{
  id v4; // x21
  void *v5; // x20

  v4 = objc_retain(a3);
  v5 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSString), "initWithData:encoding:", v4, 4);
  objc_release(v4);
  LOBYTE(self) = -[DLWAnyTLSPadding updateSchemeWithString:](self, "updateSchemeWithString:", v5);
  objc_release(v5);
  return (char)self;
}
