// -[DLWWSBackend backendReadData:state:] @ 0x1000abc14 size=0x150
id __cdecl -[DLWWSBackend backendReadData:state:](DLWWSBackend *self, SEL a2, id a3, signed __int64 *a4)
{
  NSData *v6; // x19
  unsigned int v7; // w22
  NSData *v8; // x21
  signed __int64 v9; // x8
  NSData *v10; // x20
  unsigned int v11; // w0
  __int128 v13; // [xsp+0h] [xbp-50h] BYREF
  __int128 v14; // [xsp+10h] [xbp-40h]
  __int64 v15; // [xsp+20h] [xbp-30h]

  v6 = (NSData *)objc_retain(a3);
  v15 = 0;
  v13 = 0u;
  v14 = 0u;
  sub_1000C1680(&v13, -[NSData bytes](objc_retainAutorelease(v6), "bytes", 0, 0), -[NSData length](v6, "length"));
  v7 = -[DLWWSBackend headerReceived](self, "headerReceived");
  if ( -[DLWWSBackend websocketParse:](self, "websocketParse:", &v13) )
  {
    if ( v7 != -[DLWWSBackend headerReceived](self, "headerReceived") )
    {
      sub_1000C153C(&v13);
      v8 = 0;
      v9 = 4;
LABEL_11:
      *a4 = v9;
      goto LABEL_12;
    }
    if ( !(_QWORD)v14 )
    {
      sub_1000C153C(&v13);
      v11 = -[DLWWSBackend closed](self, "closed");
      v8 = 0;
      v9 = 18;
      if ( !v11 )
        v9 = 1;
      goto LABEL_11;
    }
    if ( -[DLWWSBackend closed](self, "closed") )
      *a4 = 18;
    v10 = objc_retainAutoreleasedReturnValue(
            +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
              &OBJC_CLASS___NSData,
              "dataWithBytesNoCopy:length:freeWhenDone:",
              v15,
              (_QWORD)v14,
              1));
    objc_release(v6);
    v6 = objc_retain(v10);
    v8 = v6;
  }
  else
  {
    *a4 = 2;
    sub_1000C153C(&v13);
    v8 = 0;
  }
LABEL_12:
  objc_release(v6);
  return objc_autoreleaseReturnValue(v8);
}