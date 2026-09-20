// -[DLWHTTP2H1ConnectionWrapper processReceivedData:] @ 0x1000ee26c
void __cdecl -[DLWHTTP2H1ConnectionWrapper processReceivedData:](DLWHTTP2H1ConnectionWrapper *self, SEL a2, id a3)
{
  id v5; // x0
  id v6; // x20
  void *v7; // x21
  void *v8; // x22
  unsigned int v9; // w0
  __int64 v10; // x21
  NSString *v11; // x22
  NSDictionary *v12; // x23
  NSError *v13; // x20
  NSErrorUserInfoKey v14; // [xsp+8h] [xbp-48h] BYREF
  NSString *v15; // [xsp+10h] [xbp-40h] BYREF

  v5 = objc_retainAutorelease(a3);
  v6 = objc_retain(a3);
  v7 = objc_msgSend(v6, "bytes");
  v8 = objc_msgSend(v6, "length");
  objc_release(v6);
  v9 = llhttp_execute(&self->_parser, v7, v8);
  if ( v9 )
  {
    v10 = v9;
    v14 = NSLocalizedDescriptionKey;
    v11 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", llhttp_errno_name()));
    v15 = v11;
    v12 = objc_retainAutoreleasedReturnValue(
            +[NSDictionary dictionaryWithObjects:forKeys:count:](
              &OBJC_CLASS___NSDictionary,
              "dictionaryWithObjects:forKeys:count:",
              &v15,
              &v14,
              1));
    v13 = objc_retainAutoreleasedReturnValue(
            +[NSError errorWithDomain:code:userInfo:](
              &OBJC_CLASS___NSError,
              "errorWithDomain:code:userInfo:",
              CFSTR("DLWHTTP2H1Simulator"),
              v10,
              v12));
    -[DLWHTTP2H1ConnectionWrapper setError:](self, "setError:", v13);
    objc_release(v13);
    objc_release(v12);
    objc_release(v11);
    -[DLWHTTP2H1ConnectionWrapper close](self, "close");
  }
}
