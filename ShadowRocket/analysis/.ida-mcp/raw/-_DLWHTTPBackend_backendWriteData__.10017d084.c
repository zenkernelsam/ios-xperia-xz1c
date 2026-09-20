// -[DLWHTTPBackend backendWriteData:] @ 0x10017d084 size=0x15c
id __cdecl -[DLWHTTPBackend backendWriteData:](DLWHTTPBackend *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned __int8 v5; // w22
  unsigned __int8 v6; // w0
  unsigned __int8 v7; // w21
  DLWLogger *v8; // x21
  DLWServer *v9; // x20
  NSString *v10; // x22
  unsigned int v11; // w0
  unsigned __int64 v12; // x2
  id v13; // x0
  void *v14; // x20

  v4 = objc_retain(a3);
  v5 = -[DLWBackend isConnect](self, "isConnect");
  v6 = (unsigned __int8)-[DLWBackend flags](self, "flags");
  v7 = v6;
  if ( (v5 & 1) != 0 )
  {
    if ( (v6 & 1) == 0 && byte_100804E10 == 1 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v10 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v9, "uuid"));
      -[DLWLogger log:format:](
        v8,
        "log:format:",
        0,
        CFSTR("backend http <%@> http handshake 🙅‍♂️ => %.*s"),
        v10,
        objc_msgSend(v4, "length"),
        objc_msgSend(objc_retainAutorelease(v4), "bytes"));
      objc_release(v10);
      objc_release(v9);
      objc_release(v8);
    }
    goto LABEL_8;
  }
  v11 = -[DLWBackend flags](self, "flags");
  if ( (v7 & 2) == 0 )
  {
    v12 = v11 | 2;
LABEL_10:
    -[DLWBackend setFlags:](self, "setFlags:", v12);
    v13 = objc_retainAutoreleasedReturnValue(-[DLWHTTPBackend backendWritePlainData:](self, "backendWritePlainData:", v4));
    goto LABEL_11;
  }
  if ( (v11 & 4) != 0 )
  {
    v12 = -[DLWBackend flags](self, "flags") & 0xFFFFFFFB;
    goto LABEL_10;
  }
LABEL_8:
  v13 = objc_retain(v4);
LABEL_11:
  v14 = v13;
  objc_release(v4);
  return objc_autoreleaseReturnValue(v14);
}