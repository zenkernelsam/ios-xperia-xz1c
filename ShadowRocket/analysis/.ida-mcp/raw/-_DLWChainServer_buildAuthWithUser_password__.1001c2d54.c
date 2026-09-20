// -[DLWChainServer buildAuthWithUser:password:] @ 0x1001c2d54
id __cdecl -[DLWChainServer buildAuthWithUser:password:](DLWChainServer *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  NSMutableData *v8; // x21
  NSString *v9; // x22
  NSData *v10; // x23
  unsigned __int8 v12; // [xsp+1Eh] [xbp-32h] BYREF
  unsigned __int8 v13; // [xsp+1Fh] [xbp-31h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( -[DLWChainServer isSocks5](self, "isSocks5") )
  {
    v13 = (unsigned __int8)objc_msgSend(v6, "length");
    v12 = (unsigned __int8)objc_msgSend(v7, "length");
    v8 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", 256));
    -[NSMutableData appendBytes:length:](v8, "appendBytes:length:", "\x01", 1);
    -[NSMutableData appendBytes:length:](v8, "appendBytes:length:", &v13, 1);
    -[NSMutableData appendBytes:length:](
      v8,
      "appendBytes:length:",
      objc_msgSend(objc_retainAutorelease(v6), "UTF8String"),
      objc_msgSend(v6, "length"));
    -[NSMutableData appendBytes:length:](v8, "appendBytes:length:", &v12, 1);
    -[NSMutableData appendBytes:length:](
      v8,
      "appendBytes:length:",
      objc_msgSend(objc_retainAutorelease(v7), "UTF8String"),
      objc_msgSend(v7, "length"));
  }
  else
  {
    v9 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@:%@"), v6, v7));
    v10 = objc_retainAutoreleasedReturnValue(-[NSString dataUsingEncoding:](v9, "dataUsingEncoding:", 4));
    v8 = objc_retainAutoreleasedReturnValue(-[NSData base64EncodedDataWithOptions:](v10, "base64EncodedDataWithOptions:", 0));
    objc_release(v10);
    objc_release(v9);
  }
  objc_release(v7);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v8);
}
