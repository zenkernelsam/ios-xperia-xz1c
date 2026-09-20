// -[DLWMieruCipher prepareDecryptBytes:length:advanceState:nonceBytes:bodyBytes:bodyLength:scratchNonce:error:] @ 0x1000c67b0
bool __cdecl -[DLWMieruCipher prepareDecryptBytes:length:advanceState:nonceBytes:bodyBytes:bodyLength:scratchNonce:error:](
        DLWMieruCipher *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4,
        bool a5,
        const void **a6,
        const void **a7,
        unsigned __int64 *a8,
        char *a9,
        id *a10)
{
  _BOOL4 v13; // w26
  NSMutableData *v17; // x27
  NSUInteger v18; // x28
  NSMutableData *v19; // x24
  id v20; // x19
  id v21; // x0
  NSMutableData *v23; // x26
  _QWORD *v24; // x0
  __int64 v25; // x8
  NSMutableData *v26; // x25
  NSMutableData *v27; // x25
  _QWORD *v28; // x0
  __int64 v29; // x8
  NSMutableData *v30; // x24
  __int128 v31; // q0
  unsigned __int64 *v32; // [xsp+8h] [xbp-58h]

  v13 = a5;
  if ( -[DLWMieruCipher implicitNonceMode](self, "implicitNonceMode") )
  {
    v32 = a8;
    v17 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher implicitNonce](self, "implicitNonce"));
    v18 = -[NSMutableData length](v17, "length");
    objc_release(v17);
    if ( v18 )
    {
      if ( v13 )
      {
        -[DLWMieruCipher increaseImplicitNonce](self, "increaseImplicitNonce");
        v19 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher implicitNonce](self, "implicitNonce"));
        *a6 = -[NSMutableData bytes](objc_retainAutorelease(v19), "bytes");
        objc_release(v19);
      }
      else
      {
        v23 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher implicitNonce](self, "implicitNonce"));
        v24 = -[NSMutableData bytes](objc_retainAutorelease(v23), "bytes");
        v25 = v24[2];
        *(_OWORD *)a9 = *(_OWORD *)v24;
        *((_QWORD *)a9 + 2) = v25;
        objc_release(v23);
        -[DLWMieruCipher increaseNonceBytes:length:](self, "increaseNonceBytes:length:", a9, 24);
        *a6 = a9;
      }
      *a7 = a3;
      *a8 = a4;
      return 1;
    }
    if ( a4 > 0x17 )
    {
      if ( v13 )
      {
        v26 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", 24));
        -[DLWMieruCipher setImplicitNonce:](self, "setImplicitNonce:", v26);
        objc_release(v26);
        v27 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher implicitNonce](self, "implicitNonce"));
        v28 = -[NSMutableData mutableBytes](objc_retainAutorelease(v27), "mutableBytes");
        v29 = *((_QWORD *)a3 + 2);
        *(_OWORD *)v28 = *(_OWORD *)a3;
        v28[2] = v29;
        objc_release(v27);
        v30 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher implicitNonce](self, "implicitNonce"));
        *a6 = -[NSMutableData bytes](objc_retainAutorelease(v30), "bytes");
        objc_release(v30);
      }
      else
      {
        v31 = *(_OWORD *)a3;
        *((_QWORD *)a9 + 2) = *((_QWORD *)a3 + 2);
        *(_OWORD *)a9 = v31;
        *a6 = a9;
      }
      *a7 = (char *)a3 + 24;
      *v32 = a4 - 24;
      return 1;
    }
    if ( !a10 )
      return 0;
LABEL_7:
    v20 = objc_retainAutoreleasedReturnValue(
            -[DLWMieruCipher errorWithDescription:](
              self,
              "errorWithDescription:",
              CFSTR("ciphertext is smaller than nonce size")));
    v21 = objc_autorelease(v20);
    *a10 = v20;
    return 0;
  }
  if ( a4 <= 0x17 )
  {
    if ( !a10 )
      return 0;
    goto LABEL_7;
  }
  *a6 = a3;
  *a7 = (char *)a3 + 24;
  *a8 = a4 - 24;
  return 1;
}
