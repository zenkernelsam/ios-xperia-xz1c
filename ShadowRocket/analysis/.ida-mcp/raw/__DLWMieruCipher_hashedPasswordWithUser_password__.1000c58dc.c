// +[DLWMieruCipher hashedPasswordWithUser:password:] @ 0x1000c58dc
id __cdecl +[DLWMieruCipher hashedPasswordWithUser:password:](id a1, SEL a2, id a3, id a4)
{
  id v5; // x21
  id v6; // x22
  void *v7; // x19
  void *v8; // x20
  void *v9; // x20
  NSData *v10; // x20
  char v12; // [xsp+7h] [xbp-49h] BYREF
  unsigned __int8 md[32]; // [xsp+8h] [xbp-48h] BYREF

  v5 = objc_retain(a4);
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "dataUsingEncoding:", 4));
  objc_release(v5);
  objc_msgSend(v7, "appendData:", v8);
  objc_release(v8);
  v12 = 0;
  objc_msgSend(v7, "appendBytes:length:", &v12, 1);
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "dataUsingEncoding:", 4));
  objc_release(v6);
  objc_msgSend(v7, "appendData:", v9);
  objc_release(v9);
  CC_SHA256(objc_msgSend(objc_retainAutorelease(v7), "bytes"), (CC_LONG)objc_msgSend(v7, "length"), md);
  v10 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", md, 32));
  objc_release(v7);
  return objc_autoreleaseReturnValue(v10);
}
