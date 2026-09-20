// -[DLWMieruBackend backendReadData:state:] @ 0x1000c3e64 size=0x3c0
id __cdecl -[DLWMieruBackend backendReadData:state:](DLWMieruBackend *self, SEL a2, id a3, signed __int64 *a4)
{
  id v6; // x19
  NSMutableData *v7; // x21
  NSMutableData *v8; // x22
  NSMutableData *v9; // x23
  void *v10; // x22
  NSMutableData *v11; // x24
  char *v12; // x23
  char *v13; // x25
  int v14; // w0
  char *v15; // x24
  DLWMieruBackend *v16; // x0
  __int64 v17; // x2
  DLWMieruBackend *v18; // x0
  __int64 v19; // x2
  NSMutableData *v20; // x22
  id v21; // x22
  NSMutableData *v22; // x21
  NSMutableData *v23; // x21
  NSMutableData *v24; // x20
  NSMutableData *v25; // x20

  v6 = objc_retain(a3);
  *a4 = 0;
  if ( -[DLWBackend isDatagram](self, "isDatagram") && -[DLWMieruBackend state](self, "state") == 4 )
  {
    if ( objc_msgSend(v6, "length") )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWMieruBackend buffer](self, "buffer"));
      -[NSMutableData appendData:](v7, "appendData:", v6);
      objc_release(v7);
    }
    goto LABEL_38;
  }
  if ( objc_msgSend(v6, "length") )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWMieruBackend buffer](self, "buffer"));
    -[NSMutableData appendData:](v8, "appendData:", v6);
    objc_release(v8);
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWMieruBackend buffer](self, "buffer"));
  v10 = -[NSMutableData bytes](objc_retainAutorelease(v9), "bytes");
  objc_release(v9);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWMieruBackend buffer](self, "buffer"));
  v12 = -[NSMutableData length](v11, "length");
  objc_release(v11);
  if ( !v12 )
  {
LABEL_34:
    if ( -[DLWMieruBackend state](self, "state") != 4 )
      goto LABEL_42;
    if ( -[DLWMieruBackend repCode](self, "repCode") )
    {
      v21 = 0;
      *a4 |= 0x12uLL;
      goto LABEL_43;
    }
    if ( !-[DLWBackend isDatagram](self, "isDatagram") )
    {
      v22 = objc_retainAutoreleasedReturnValue(-[DLWMieruBackend buffer](self, "buffer"));
      v21 = -[NSMutableData length](v22, "length");
      objc_release(v22);
      if ( v21 )
      {
        v23 = objc_retainAutoreleasedReturnValue(-[DLWMieruBackend buffer](self, "buffer"));
        v21 = -[NSMutableData copy](v23, "copy");
        objc_release(v23);
        v24 = objc_retainAutoreleasedReturnValue(-[DLWMieruBackend buffer](self, "buffer"));
        -[NSMutableData setLength:](v24, "setLength:", 0);
        objc_release(v24);
      }
      goto LABEL_43;
    }
LABEL_38:
    v21 = objc_retainAutoreleasedReturnValue(-[DLWMieruBackend backendReadNextDatagram](self, "backendReadNextDatagram"));
    goto LABEL_43;
  }
  v13 = 0;
  while ( 1 )
  {
    v14 = -[DLWMieruBackend state](self, "state");
    if ( v14 > 1 )
    {
      switch ( v14 )
      {
        case 2:
          v15 = v13 + 1;
          v17 = (unsigned __int8)v13[(_QWORD)v10] + 2LL;
          v16 = self;
          goto LABEL_19;
        case 3:
          if ( v12 - v13 < -[DLWMieruBackend pendingLength](self, "pendingLength") )
            goto LABEL_32;
          v15 = &v13[-[DLWMieruBackend pendingLength](self, "pendingLength")];
          -[DLWMieruBackend setState:](self, "setState:", 4);
          -[DLWMieruBackend setResponseReceived:](
            self,
            "setResponseReceived:",
            -[DLWMieruBackend repCode](self, "repCode") == 0);
          *a4 |= 4uLL;
          goto LABEL_30;
        case 4:
LABEL_32:
          v15 = v13;
          if ( !v13 )
            goto LABEL_34;
LABEL_33:
          v20 = objc_retainAutoreleasedReturnValue(-[DLWMieruBackend buffer](self, "buffer"));
          -[NSMutableData replaceBytesInRange:withBytes:length:](
            v20,
            "replaceBytesInRange:withBytes:length:",
            0,
            v15,
            0,
            0);
          objc_release(v20);
          goto LABEL_34;
      }
      goto LABEL_24;
    }
    if ( !v14 )
      break;
    if ( v14 == 1 )
    {
      v15 = v13 + 1;
      -[DLWMieruBackend setAtyp:](self, "setAtyp:", (unsigned __int8)v13[(_QWORD)v10]);
      if ( -[DLWMieruBackend atyp](self, "atyp") == 1 )
      {
        v16 = self;
        v17 = 6;
        goto LABEL_19;
      }
      if ( -[DLWMieruBackend atyp](self, "atyp") == 4 )
      {
        v16 = self;
        v17 = 18;
LABEL_19:
        -[DLWMieruBackend setPendingLength:](v16, "setPendingLength:", v17);
        v18 = self;
        v19 = 3;
      }
      else
      {
        if ( -[DLWMieruBackend atyp](self, "atyp") != 3 )
          goto LABEL_41;
        v18 = self;
        v19 = 2;
      }
LABEL_29:
      -[DLWMieruBackend setState:](v18, "setState:", v19);
      goto LABEL_30;
    }
LABEL_24:
    v15 = v13;
LABEL_30:
    v13 = v15;
    if ( v15 >= v12 )
      goto LABEL_33;
  }
  if ( (unsigned __int64)(v12 - v13) < 3 )
    goto LABEL_32;
  if ( v13[(_QWORD)v10] == 5 )
  {
    -[DLWMieruBackend setRepCode:](self, "setRepCode:", (unsigned __int8)v13[(_QWORD)v10 + 1]);
    v15 = v13 + 3;
    v18 = self;
    v19 = 1;
    goto LABEL_29;
  }
LABEL_41:
  *a4 |= 0x12uLL;
  v25 = objc_retainAutoreleasedReturnValue(-[DLWMieruBackend buffer](self, "buffer"));
  -[NSMutableData setLength:](v25, "setLength:", 0);
  objc_release(v25);
LABEL_42:
  v21 = 0;
LABEL_43:
  objc_release(v6);
  return objc_autoreleaseReturnValue(v21);
}