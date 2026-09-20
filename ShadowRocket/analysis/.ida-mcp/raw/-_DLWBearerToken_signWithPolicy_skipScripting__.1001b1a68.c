// -[DLWBearerToken signWithPolicy:skipScripting:] @ 0x1001b1a68
id __cdecl -[DLWBearerToken signWithPolicy:skipScripting:](DLWBearerToken *self, SEL a2, id a3, bool a4)
{
  _BOOL4 v4; // w21
  id v6; // x22
  void *v7; // x19
  const char *v8; // x2
  void *v9; // x21
  void *v10; // x23
  char *v11; // x21
  char *v12; // x22
  __int64 v13; // x0
  void *v14; // x21
  NSString *v15; // x20

  v4 = a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
  objc_msgSend(v7, "increaseLengthBy:", 20);
  if ( v4 )
    v8 = "1";
  else
    v8 = "0";
  objc_msgSend(v7, "appendBytes:length:", v8, 1);
  v9 = objc_msgSend(objc_retainAutorelease(v6), "UTF8String");
  v10 = objc_msgSend(v6, "length");
  objc_release(v6);
  objc_msgSend(v7, "appendBytes:length:", v9, v10);
  v11 = (char *)objc_msgSend(objc_retainAutorelease(v7), "mutableBytes");
  v12 = (char *)objc_msgSend(v7, "length") - 20;
  v13 = sub_1002686EC();
  sub_100271474(v13, self->_signKey, 20, v11 + 20, v12, v11, 0);
  v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "base64EncodedStringWithOptions:", 0));
  v15 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("Bearer %@"), v14));
  objc_release(v14);
  objc_release(v7);
  return objc_autoreleaseReturnValue(v15);
}
