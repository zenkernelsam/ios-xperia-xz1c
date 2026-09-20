// -[DLWMieruCipher encrypt:nonce:error:] @ 0x1000c6f90
id __cdecl -[DLWMieruCipher encrypt:nonce:error:](DLWMieruCipher *self, SEL a2, id a3, id a4, id *a5)
{
  id v8; // x19
  id v9; // x20
  NSData *v10; // x23
  void *v11; // x24
  NSMutableData *v12; // x23
  void *v13; // x24
  void *v14; // x25
  void *v15; // x26
  void *v16; // x27
  NSData *v17; // x28
  id v18; // x0
  NSMutableData *v19; // x22
  id v20; // x0
  __int64 v22; // [xsp+8h] [xbp-58h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  if ( objc_msgSend(v9, "length") == (void *)24
    && (v10 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher key](self, "key")),
        v11 = -[NSData length](v10, "length"),
        objc_release(v10),
        v11 == (void *)32) )
  {
    v12 = objc_retainAutoreleasedReturnValue(
            +[NSMutableData dataWithLength:](
              &OBJC_CLASS___NSMutableData,
              "dataWithLength:",
              (char *)objc_msgSend(v8, "length") + 16));
    v22 = 0;
    v13 = -[NSMutableData mutableBytes](objc_retainAutorelease(v12), "mutableBytes");
    v14 = objc_msgSend(objc_retainAutorelease(v8), "bytes");
    v15 = objc_msgSend(v8, "length");
    v16 = objc_msgSend(objc_retainAutorelease(v9), "bytes");
    v17 = objc_retainAutoreleasedReturnValue(-[DLWMieruCipher key](self, "key"));
    LODWORD(v13) = sub_1000049B8(
                     v13,
                     &v22,
                     v14,
                     v15,
                     0,
                     0,
                     0,
                     v16,
                     -[NSData bytes](objc_retainAutorelease(v17), "bytes"));
    objc_release(v17);
    if ( (_DWORD)v13 )
    {
      if ( a5 )
      {
        v18 = objc_autorelease(
                objc_retainAutoreleasedReturnValue(
                  -[DLWMieruCipher errorWithDescription:](
                    self,
                    "errorWithDescription:",
                    CFSTR("xchacha20 encrypt failed"))));
        v19 = 0;
        *a5 = v18;
      }
      else
      {
        v19 = 0;
      }
    }
    else
    {
      -[NSMutableData setLength:](v12, "setLength:", v22);
      v19 = objc_retain(v12);
    }
    objc_release(v12);
  }
  else if ( a5 )
  {
    v20 = objc_autorelease(
            objc_retainAutoreleasedReturnValue(
              -[DLWMieruCipher errorWithDescription:](
                self,
                "errorWithDescription:",
                CFSTR("invalid mieru encrypt parameters"))));
    v19 = 0;
    *a5 = v20;
  }
  else
  {
    v19 = 0;
  }
  objc_release(v9);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v19);
}
