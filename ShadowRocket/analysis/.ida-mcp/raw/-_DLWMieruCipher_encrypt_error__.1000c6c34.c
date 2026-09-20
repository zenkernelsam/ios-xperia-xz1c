// -[DLWMieruCipher encrypt:error:] @ 0x1000c6c34
id __cdecl -[DLWMieruCipher encrypt:error:](DLWMieruCipher *self, SEL a2, id a3, id *a4)
{
  id v6; // x20
  NSMutableData *v7; // x22
  NSUInteger v8; // x23
  NSMutableData *v9; // x22
  char v10; // w23
  NSMutableData *v11; // x0
  id v12; // x22
  void *v13; // x23
  id v14; // x19
  NSMutableData *v15; // x20

  v6 = objc_retain(a3);
  if ( -[DLWMieruCipher implicitNonceMode](self, "implicitNonceMode") )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher implicitNonce](self, "implicitNonce"));
    v8 = -[NSMutableData length](v7, "length");
    objc_release(v7);
    if ( v8 )
    {
      -[DLWMieruCipher increaseImplicitNonce](self, "increaseImplicitNonce");
      v9 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher implicitNonce](self, "implicitNonce"));
      v10 = 0;
      goto LABEL_7;
    }
    v12 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher randomNonce](self, "randomNonce"));
    v13 = objc_msgSend(v12, "mutableCopy");
    -[DLWMieruCipher setImplicitNonce:](self, "setImplicitNonce:", v13);
    objc_release(v13);
    objc_release(v12);
    v11 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher implicitNonce](self, "implicitNonce"));
  }
  else
  {
    v11 = (NSMutableData *)objc_retainAutoreleasedReturnValue(-[DLWMieruCipher randomNonce](self, "randomNonce"));
  }
  v9 = v11;
  v10 = 1;
LABEL_7:
  v14 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher encrypt:nonce:error:](self, "encrypt:nonce:error:", v6, v9, a4));
  objc_release(v6);
  if ( v14 )
  {
    if ( (v10 & 1) != 0 )
    {
      v15 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithData:](&OBJC_CLASS___NSMutableData, "dataWithData:", v9));
      -[NSMutableData appendData:](v15, "appendData:", v14);
    }
    else
    {
      v15 = (NSMutableData *)objc_retain(v14);
    }
  }
  else
  {
    v15 = 0;
  }
  objc_release(v14);
  objc_release(v9);
  return objc_autoreleaseReturnValue(v15);
}
