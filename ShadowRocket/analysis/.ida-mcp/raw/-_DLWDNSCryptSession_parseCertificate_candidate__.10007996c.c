// -[DLWDNSCryptSession parseCertificate:candidate:] @ 0x10007996c size=0x19c
bool __cdecl -[DLWDNSCryptSession parseCertificate:candidate:](
        DLWDNSCryptSession *self,
        SEL a2,
        id a3,
        $4FF8FAA7281FE5C4E0D50F50AA7EBB80 *a4)
{
  id v6; // x19
  _DWORD *v7; // x21
  unsigned int v8; // w24
  bool v9; // w23
  unsigned int v11; // w26
  time_t v12; // x25
  time_t v13; // x0
  __int64 v14; // x3
  time_t v15; // x26
  int v16; // w0
  __int128 v17; // q1
  _OWORD v18[2]; // [xsp+8h] [xbp-68h] BYREF

  v6 = objc_retain(a3);
  if ( (unsigned __int64)objc_msgSend(v6, "length") < 0x7C
    || (v7 = objc_msgSend(objc_retainAutorelease(v6), "bytes"),
        (unsigned int)sodium_memcmp((char *)v7, "DNSCr6fnvWj8", 4))
    || (v8 = __rev16(*((unsigned __int16 *)v7 + 2)), v8 - 3 < 0xFFFFFFFE)
    || __rev16(*((unsigned __int16 *)v7 + 3))
    || (unsigned int)crypto_sign_verify_detached(
                       (__int64)(v7 + 2),
                       (__int64)(v7 + 18),
                       (__int64)objc_msgSend(v6, "length") - 72,
                       (__int64)-[NSData bytes](self->_providerPublicKey, "bytes")) )
  {
    v9 = 0;
  }
  else
  {
    v11 = v7[30];
    v12 = bswap32(v7[29]);
    v13 = time(0);
    v9 = 0;
    if ( v13 >= v12 )
    {
      v15 = bswap32(v11);
      if ( v13 < v15 )
      {
        if ( v8 == 2 )
          v16 = crypto_box_curve25519xchacha20poly1305_beforenm(
                  (__int64)v18,
                  (__int64)(v7 + 18),
                  (__int64)self->_clientSecretKey,
                  v14);
        else
          v16 = crypto_box_beforenm();
        v9 = v16 == 0;
        if ( !v16 )
        {
          a4->var0 = 1;
          a4->var1 = v8;
          a4->var2 = bswap32(v7[28]);
          a4->var3 = v12;
          a4->var4 = v15;
          *(_QWORD *)a4->var5 = *((_QWORD *)v7 + 13);
          v17 = v18[1];
          *(_OWORD *)a4->var6 = v18[0];
          *(_OWORD *)&a4->var6[16] = v17;
        }
        sodium_memzero(v18, 0x20u);
      }
    }
  }
  objc_release(v6);
  return v9;
}