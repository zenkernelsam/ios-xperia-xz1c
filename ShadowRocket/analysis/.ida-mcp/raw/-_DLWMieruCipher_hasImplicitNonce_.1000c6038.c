// -[DLWMieruCipher hasImplicitNonce] @ 0x1000c6038
bool __cdecl -[DLWMieruCipher hasImplicitNonce](DLWMieruCipher *self, SEL a2)
{
  NSMutableData *v2; // x19
  bool v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher implicitNonce](self, "implicitNonce"));
  v3 = -[NSMutableData length](v2, "length") != 0;
  objc_release(v2);
  return v3;
}
