// -[DLWMieruCipher applyPrintablePrefixToNonce:length:] @ 0x1000c62dc
void __cdecl -[DLWMieruCipher applyPrintablePrefixToNonce:length:](
        DLWMieruCipher *self,
        SEL a2,
        id a3,
        unsigned __int64 a4)
{
  id v5; // x19
  void *v6; // x0
  unsigned __int64 v7; // x21
  _BYTE *v8; // x0
  _BYTE *v9; // x20
  int v10; // w8
  unsigned int v11; // w8

  v5 = objc_retain(a3);
  v6 = objc_msgSend(v5, "length");
  if ( (unsigned __int64)v6 >= a4 )
    v7 = a4;
  else
    v7 = (unsigned __int64)v6;
  v8 = objc_msgSend(objc_retainAutorelease(v5), "mutableBytes");
  if ( v7 )
  {
    v9 = v8;
    do
    {
      v10 = (char)*v9;
      if ( (unsigned int)(v10 - 32) >= 0x5F )
      {
        if ( (v10 & 0x80000000) == 0 || (v11 = v10 & 0x7F, v11 < 0x20) || v11 == 127 )
          LOBYTE(v11) = arc4random_uniform(0x5Fu) + 32;
        *v9 = v11;
      }
      ++v9;
      --v7;
    }
    while ( v7 );
  }
  objc_release(v5);
}
