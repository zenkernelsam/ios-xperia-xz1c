// -[DLWConfigReader generateP12RootCertWithPassphrase:] @ 0x100169498
id __cdecl -[DLWConfigReader generateP12RootCertWithPassphrase:](DLWConfigReader *self, SEL a2, id a3)
{
  NSString *v3; // x19
  __int64 i; // x23
  NSString *v5; // x20
  __int64 v6; // x0
  NSDictionary *v7; // x20
  int v8; // w21
  NSData *v9; // x21
  NSString *v10; // x22
  _BYTE v12[16]; // [xsp-10h] [xbp-70h] BYREF
  __int64 v13; // [xsp+0h] [xbp-60h] BYREF
  _QWORD v14[2]; // [xsp+8h] [xbp-58h] BYREF
  _QWORD v15[2]; // [xsp+18h] [xbp-48h] BYREF

  v3 = (NSString *)objc_retain(a3);
  if ( !-[NSString length](v3, "length") )
  {
    for ( i = 0; i != 16; i += 2 )
      *(_WORD *)&v12[i] = (unsigned __int16)objc_msgSend(
                                              CFSTR("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"),
                                              "characterAtIndex:",
                                              arc4random_uniform((uint32_t)objc_msgSend(
                                                                             CFSTR("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"),
                                                                             "length")));
    v5 = objc_retainAutoreleasedReturnValue(+[NSString stringWithCharacters:length:](&OBJC_CLASS___NSString, "stringWithCharacters:length:", v12, 8));
    objc_release(v3);
    v3 = v5;
  }
  v6 = sub_100168750(-[NSString UTF8String](objc_retainAutorelease(v3), "UTF8String"));
  v7 = (NSDictionary *)v6;
  if ( v6 )
  {
    v13 = 0;
    v8 = sub_1002E4224(v6, &v13);
    sub_1002E41E0(v7);
    v9 = objc_retainAutoreleasedReturnValue(
           +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
             &OBJC_CLASS___NSData,
             "dataWithBytesNoCopy:length:freeWhenDone:",
             v13,
             v8,
             0));
    v10 = objc_retainAutoreleasedReturnValue(-[NSData base64EncodedStringWithOptions:](v9, "base64EncodedStringWithOptions:", 0));
    sub_1002DC00C(v13);
    v14[0] = CFSTR("ca-p12");
    v14[1] = CFSTR("ca-passphrase");
    v15[0] = v10;
    v15[1] = v3;
    v7 = objc_retainAutoreleasedReturnValue(
           +[NSDictionary dictionaryWithObjects:forKeys:count:](
             &OBJC_CLASS___NSDictionary,
             "dictionaryWithObjects:forKeys:count:",
             v15,
             v14,
             2));
    objc_release(v10);
    objc_release(v9);
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v7);
}
