// -[DLWMieruSession expectedMetadataLength] @ 0x10009f32c size=0x84
unsigned __int64 __cdecl -[DLWMieruSession expectedMetadataLength](DLWMieruSession *self, SEL a2)
{
  DLWMieruCipher *v3; // x20
  unsigned int v4; // w21
  DLWMieruCipher *v5; // x20
  unsigned __int64 v6; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession recvCipher](self, "recvCipher"));
  v4 = -[DLWMieruCipher implicitNonceMode](v3, "implicitNonceMode");
  objc_release(v3);
  if ( !v4 )
    return 72;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession recvCipher](self, "recvCipher"));
  if ( -[DLWMieruCipher hasImplicitNonce](v5, "hasImplicitNonce") )
    v6 = 48;
  else
    v6 = 72;
  objc_release(v5);
  return v6;
}