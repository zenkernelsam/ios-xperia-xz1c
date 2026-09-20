// -[DLWMieruCipher applyCommon64PrefixToNonce:length:] @ 0x1000c6274
void __cdecl -[DLWMieruCipher applyCommon64PrefixToNonce:length:](
        DLWMieruCipher *self,
        SEL a2,
        id a3,
        unsigned __int64 a4)
{
  id v5; // x19
  void *v6; // x0
  _BYTE *i; // x0

  v5 = objc_retain(a3);
  v6 = objc_msgSend(v5, "length");
  if ( (unsigned __int64)v6 < a4 )
    a4 = (unsigned __int64)v6;
  for ( i = objc_msgSend(objc_retainAutorelease(v5), "mutableBytes"); a4; --a4 )
  {
    *i = a0123456789abcd_5[*i & 0x3F];
    ++i;
  }
  objc_release(v5);
}
