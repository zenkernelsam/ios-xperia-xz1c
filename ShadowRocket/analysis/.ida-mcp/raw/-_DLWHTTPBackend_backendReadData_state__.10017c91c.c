// -[DLWHTTPBackend backendReadData:state:] @ 0x10017c91c size=0x460
id __cdecl -[DLWHTTPBackend backendReadData:state:](DLWHTTPBackend *self, SEL a2, id a3, signed __int64 *a4)
{
  id v6; // x19
  _BYTE *v7; // x26
  char *v8; // x22
  char *v9; // x23
  __int64 error_pos; // x0
  __int64 v11; // x8
  NSMutableData *v12; // x20
  signed __int64 v13; // x8
  DLWLogger *v14; // x22
  DLWServer *v15; // x20
  NSString *v16; // x23
  _BYTE *v17; // x24
  char *v18; // x0
  char *v19; // x21
  unsigned __int64 lastLocation; // x22
  char *v21; // x23
  _BOOL4 v22; // w24
  DLWLogger *v23; // x22
  DLWServer *v24; // x20
  NSString *v25; // x23
  NSData *v26; // x0
  unsigned __int64 v28; // x12
  unsigned __int64 v29; // x11

  v6 = objc_retain(a3);
  *a4 = 0;
  if ( !-[DLWBackend isConnect](self, "isConnect") )
  {
    if ( (unsigned int)llhttp_execute(
                         &self->parser,
                         objc_msgSend(objc_retainAutorelease(v6), "bytes"),
                         objc_msgSend(v6, "length")) )
    {
      if ( byte_100804E10 == 1 )
      {
        v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v15 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
        v16 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v15, "uuid"));
        -[DLWLogger log:format:](
          v14,
          "log:format:",
          0,
          CFSTR("backend http <%@> http parse error => %.*s"),
          v16,
          objc_msgSend(v6, "length"),
          objc_msgSend(objc_retainAutorelease(v6), "bytes"));
        objc_release(v16);
        objc_release(v15);
        objc_release(v14);
      }
      *a4 = 2;
    }
    else if ( (-[DLWBackend flags](self, "flags") & 4) != 0 )
    {
      llhttp_reset(&self->parser);
    }
    goto LABEL_33;
  }
  if ( (-[DLWBackend flags](self, "flags") & 1) == 0 )
  {
    v7 = 0;
    do
    {
      if ( v7 >= objc_msgSend(v6, "length") || (-[DLWBackend flags](self, "flags") & 0x10) != 0 )
        break;
      v8 = &v7[(_QWORD)objc_msgSend(objc_retainAutorelease(v6), "bytes")];
      v9 = (char *)((_BYTE *)objc_msgSend(v6, "length") - v7);
      if ( (unsigned int)llhttp_execute(&self->parser, v8, v9) )
        error_pos = llhttp_get_error_pos(&self->parser);
      else
        error_pos = 0;
      v11 = error_pos - (_QWORD)v8;
      if ( !error_pos )
        v11 = (__int64)v9;
      v7 += v11;
    }
    while ( v11 );
    if ( v7 != objc_msgSend(v6, "length") || (-[DLWBackend flags](self, "flags") & 0x10) != 0 )
    {
      if ( byte_100804E10 == 1 )
      {
        v23 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v24 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
        v25 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v24, "uuid"));
        -[DLWLogger log:format:](
          v23,
          "log:format:",
          0,
          CFSTR("backend http <%@> http handshake 🙅‍♂️ => %ld,%ld, %.*s"),
          v25,
          v7,
          objc_msgSend(v6, "length"),
          objc_msgSend(v6, "length"),
          objc_msgSend(objc_retainAutorelease(v6), "bytes"));
        objc_release(v25);
        objc_release(v24);
        objc_release(v23);
      }
      v12 = 0;
      v13 = 2;
      goto LABEL_30;
    }
    if ( (-[DLWBackend flags](self, "flags") & 1) == 0 )
    {
      v12 = 0;
      v13 = 1;
LABEL_30:
      *a4 = v13;
      goto LABEL_35;
    }
    llhttp_reset(&self->parser);
    *a4 = 4;
    v26 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
LABEL_34:
    v12 = (NSMutableData *)v26;
    goto LABEL_35;
  }
  if ( (-[DLWBackend flags](self, "flags") & 0xC0) == 0 )
  {
LABEL_33:
    v26 = (NSData *)objc_retain(v6);
    goto LABEL_34;
  }
  v17 = objc_msgSend(objc_retainAutorelease(v6), "bytes");
  v18 = (char *)objc_msgSend(v6, "length");
  v19 = v18;
  lastLocation = self->lastLocation;
  if ( !v18 )
  {
    v21 = 0;
    v22 = 0;
LABEL_46:
    if ( lastLocation != 53
      || (-[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x80), !v22) )
    {
      v12 = 0;
      goto LABEL_35;
    }
    v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "subdataWithRange:", v21, v19 - v21));
    goto LABEL_34;
  }
  if ( lastLocation <= 0x35 )
    v21 = (char *)(53 - lastLocation);
  else
    v21 = 0;
  if ( lastLocation > 0x34 )
  {
    v22 = 1;
    goto LABEL_46;
  }
  v28 = 0;
  while ( 1 )
  {
    v29 = v28;
    if ( aHttp11200OkSer[lastLocation + v28] != v17[v28] )
      break;
    self->lastLocation = lastLocation + v28 + 1;
    if ( v18 - 1 == (char *)v28 )
    {
      v22 = 0;
      v21 = v18;
      lastLocation += v28 + 1;
      goto LABEL_46;
    }
    ++v28;
    if ( v21 == (char *)(v29 + 1) )
    {
      v22 = v28 < (unsigned __int64)v18;
      lastLocation += v29 + 1;
      goto LABEL_46;
    }
  }
  -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x80);
  if ( !lastLocation )
    goto LABEL_33;
  v12 = objc_retainAutoreleasedReturnValue(
          +[NSMutableData dataWithBytes:length:](
            &OBJC_CLASS___NSMutableData,
            "dataWithBytes:length:",
            "HTTP/1.1 200 OK\r\nServer: Caddy\r\nContent-Length: 0\r\n\r\n",
            lastLocation));
  -[NSMutableData appendData:](v12, "appendData:", v6);
LABEL_35:
  objc_release(v6);
  return objc_autoreleaseReturnValue(v12);
}