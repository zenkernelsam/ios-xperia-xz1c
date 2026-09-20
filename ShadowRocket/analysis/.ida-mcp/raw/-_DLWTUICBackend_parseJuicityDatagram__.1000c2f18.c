// -[DLWTUICBackend parseJuicityDatagram:] @ 0x1000c2f18 size=0x3c0
id __cdecl -[DLWTUICBackend parseJuicityDatagram:](DLWTUICBackend *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned __int8 *v5; // x21
  NSMutableData *v6; // x22
  NSMutableData *v7; // x21
  NSMutableData *v8; // x23
  NSMutableData *v9; // x24
  char *v10; // x23
  int v11; // w25
  int v12; // w0
  __int64 v13; // x2
  __int64 v14; // x2
  DLWTUICBackend *v15; // x0
  char *v16; // x24
  NSMutableData *v17; // x22
  NSMutableData *v18; // x23
  NSMutableData *v20; // x25
  NSMutableData *v21; // x22
  char *v22; // x3
  unsigned __int8 *v23; // x2

  v4 = objc_retain(a3);
  v5 = (unsigned __int8 *)objc_msgSend(objc_retainAutorelease(v4), "bytes");
  v6 = objc_retainAutoreleasedReturnValue(-[DLWTUICBackend message](self, "message"));
  objc_release(v6);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWTUICBackend message](self, "message"));
    -[NSMutableData appendData:](v7, "appendData:", v4);
    objc_release(v7);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWTUICBackend message](self, "message"));
    v5 = (unsigned __int8 *)-[NSMutableData bytes](objc_retainAutorelease(v8), "bytes");
    objc_release(v8);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWTUICBackend message](self, "message"));
    v10 = -[NSMutableData length](v9, "length");
    objc_release(v9);
    if ( v10 )
      goto LABEL_5;
    goto LABEL_39;
  }
  v10 = (char *)objc_msgSend(v4, "length");
  if ( !v10 )
  {
LABEL_39:
    v17 = 0;
    goto LABEL_40;
  }
  do
  {
LABEL_5:
    while ( 1 )
    {
      v11 = *v5;
      v12 = -[DLWTUICBackend state](self, "state");
      if ( v12 > 2 )
        break;
      if ( v12 )
      {
        if ( v12 == 1 )
        {
          -[DLWTUICBackend setPending:](self, "setPending:", (unsigned __int8)(v11 + 2));
          v15 = self;
          v13 = 2;
LABEL_29:
          -[DLWTUICBackend setState:](v15, "setState:", v13);
          goto LABEL_30;
        }
        if ( v12 == 2 )
        {
          if ( (unsigned __int64)v10 < -[DLWTUICBackend pending](self, "pending") )
          {
            -[DLWTUICBackend setPending:](self, "setPending:", 0);
            goto LABEL_39;
          }
          v5 += -[DLWTUICBackend pending](self, "pending");
          v10 -= -[DLWTUICBackend pending](self, "pending");
          -[DLWTUICBackend setPending:](self, "setPending:", 0);
          -[DLWTUICBackend setState:](self, "setState:", 3);
          if ( !v10 )
            goto LABEL_39;
        }
      }
      else
      {
        switch ( v11 )
        {
          case 4:
            v14 = 18;
            goto LABEL_27;
          case 3:
            v13 = 1;
LABEL_28:
            v15 = self;
            goto LABEL_29;
          case 1:
            v14 = 6;
LABEL_27:
            -[DLWTUICBackend setPending:](self, "setPending:", v14);
            v13 = 2;
            goto LABEL_28;
        }
LABEL_30:
        ++v5;
        if ( !--v10 )
          goto LABEL_39;
      }
    }
    if ( v12 == 3 )
    {
      -[DLWTUICBackend setMessageLength:](self, "setMessageLength:", (unsigned int)(v11 << 8));
      v15 = self;
      v13 = 4;
      goto LABEL_29;
    }
    if ( v12 == 4 )
    {
      -[DLWTUICBackend setMessageLength:](
        self,
        "setMessageLength:",
        (unsigned int)-[DLWTUICBackend messageLength](self, "messageLength") | v11);
      if ( -[DLWTUICBackend messageLength](self, "messageLength") )
        v13 = 5;
      else
        v13 = 0;
      goto LABEL_28;
    }
  }
  while ( v12 != 5 );
  v16 = v10;
  if ( (unsigned __int64)v10 > -[DLWTUICBackend messageLength](self, "messageLength") )
    v16 = (char *)-[DLWTUICBackend messageLength](self, "messageLength");
  -[DLWTUICBackend setMessageLength:](
    self,
    "setMessageLength:",
    (unsigned __int16)(-[DLWTUICBackend messageLength](self, "messageLength") - (_WORD)v16));
  if ( -[DLWTUICBackend messageLength](self, "messageLength") )
  {
    if ( v6 )
      goto LABEL_39;
    v17 = objc_retainAutoreleasedReturnValue(-[DLWTUICBackend message](self, "message"));
    objc_release(v17);
    if ( v17 )
    {
      v18 = objc_retainAutoreleasedReturnValue(-[DLWTUICBackend message](self, "message"));
      -[NSMutableData appendBytes:length:](v18, "appendBytes:length:", v5, v16);
      v17 = 0;
      goto LABEL_49;
    }
    v23 = v5;
    v22 = v16;
LABEL_48:
    v18 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithBytes:length:](&OBJC_CLASS___NSMutableData, "dataWithBytes:length:", v23, v22));
    -[DLWTUICBackend setMessage:](self, "setMessage:", v18);
LABEL_49:
    objc_release(v18);
  }
  else
  {
    -[DLWTUICBackend setState:](self, "setState:", 0);
    v20 = objc_retainAutoreleasedReturnValue(-[DLWTUICBackend message](self, "message"));
    objc_release(v20);
    if ( v6 || !v20 )
    {
      v17 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v5, v16));
    }
    else
    {
      v21 = objc_retainAutoreleasedReturnValue(-[DLWTUICBackend message](self, "message"));
      -[NSMutableData appendBytes:length:](v21, "appendBytes:length:", v5, v16);
      objc_release(v21);
      v17 = objc_retainAutoreleasedReturnValue(-[DLWTUICBackend message](self, "message"));
      -[DLWTUICBackend setMessage:](self, "setMessage:", 0);
    }
    v22 = (char *)(v10 - v16);
    if ( v10 != v16 )
    {
      v23 = (unsigned __int8 *)&v16[(_QWORD)v5];
      goto LABEL_48;
    }
  }
LABEL_40:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v17);
}