// -[DLWMieruCipher decrypt:nonce:error:] @ 0x1000c7180
id __cdecl -[DLWMieruCipher decrypt:nonce:error:](DLWMieruCipher *self, SEL a2, id a3, id a4, id *a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x22
  id v11; // x0

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  if ( objc_msgSend(v9, "length") == (void *)24 )
  {
    v10 = objc_retainAutoreleasedReturnValue(
            -[DLWMieruCipher decryptBodyBytes:length:nonceBytes:error:](
              self,
              "decryptBodyBytes:length:nonceBytes:error:",
              objc_msgSend(objc_retainAutorelease(v8), "bytes"),
              objc_msgSend(v8, "length"),
              objc_msgSend(objc_retainAutorelease(v9), "bytes"),
              a5));
  }
  else if ( a5 )
  {
    v11 = objc_autorelease(
            objc_retainAutoreleasedReturnValue(
              -[DLWMieruCipher errorWithDescription:](
                self,
                "errorWithDescription:",
                CFSTR("invalid mieru decrypt parameters"))));
    v10 = 0;
    *a5 = v11;
  }
  else
  {
    v10 = 0;
  }
  objc_release(v9);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v10);
}
