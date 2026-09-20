// -[DLWHTTP2ProxyResponse applyHTTPMessage:] @ 0x1000f9cdc
void __cdecl -[DLWHTTP2ProxyResponse applyHTTPMessage:](DLWHTTP2ProxyResponse *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x21
  void *v6; // x21
  void *v7; // x22
  void *v8; // x21
  _QWORD v9[5]; // [xsp+8h] [xbp-48h] BYREF

  v4 = objc_retain(a3);
  if ( (__int64)objc_msgSend(v4, "statusCode") >= 1 )
    -[DLWHTTP2ProxyResponse setStatusCode:](self, "setStatusCode:", objc_msgSend(v4, "statusCode"));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "headerFields"));
  v9[0] = _NSConcreteStackBlock;
  v9[1] = 3254779904LL;
  v9[2] = sub_1000F9DDC;
  v9[3] = &unk_10071B840;
  v9[4] = self;
  objc_msgSend(v5, "enumerateKeysAndObjectsUsingBlock:", v9);
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "body"));
  v7 = objc_msgSend(v6, "length");
  objc_release(v6);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "body"));
    -[DLWHTTP2ProxyMessage setBody:](self, "setBody:", v8);
    objc_release(v8);
  }
  objc_release(v4);
}
