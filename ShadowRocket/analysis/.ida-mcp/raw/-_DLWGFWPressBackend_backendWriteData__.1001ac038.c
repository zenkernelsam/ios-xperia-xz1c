// -[DLWGFWPressBackend backendWriteData:] @ 0x1001ac038 size=0x108
id __cdecl -[DLWGFWPressBackend backendWriteData:](DLWGFWPressBackend *self, SEL a2, id a3)
{
  id v4; // x20
  __int64 v5; // x0
  void *v6; // x21
  void *v7; // x22
  __int128 v9; // [xsp+0h] [xbp-50h] BYREF
  __int64 v10; // [xsp+10h] [xbp-40h]
  __int64 v11; // [xsp+20h] [xbp-30h]

  v11 = 0;
  v4 = objc_retain(a3);
  v5 = sub_1001B173C(objc_msgSend(v4, "length", 0, 0, 0, 0));
  sub_1000C14E4(&v9, v5);
  v10 = 46;
  v6 = objc_msgSend(objc_retainAutorelease(v4), "bytes");
  v7 = objc_msgSend(v4, "length");
  objc_release(v4);
  sub_1000C15A0(&v9, v6, v7);
  if ( self->packet )
  {
    sub_1001B177C(self->encryptor, &v9);
  }
  else
  {
    -[DLWGFWPressBackend doHTTPHandshake:](self, "doHTTPHandshake:", &v9);
    sub_1001B177C(self->encryptor, &v9);
    -[DLWBackend setFlags:](self, "setFlags:", 0);
  }
  return objc_autoreleaseReturnValue(
           objc_retainAutoreleasedReturnValue(
             +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
               &OBJC_CLASS___NSData,
               "dataWithBytesNoCopy:length:freeWhenDone:",
               v11,
               v10,
               1)));
}