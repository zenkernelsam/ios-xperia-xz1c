// -[DLWXHTTPConfig initWithServer:] @ 0x10014534c
DLWXHTTPConfig *__cdecl -[DLWXHTTPConfig initWithServer:](DLWXHTTPConfig *self, SEL a2, id a3)
{
  id v4; // x19
  __int64 v5; // x1
  DLWXHTTPConfig *v6; // x20
  void *v7; // x21
  void *v8; // x21
  void *v9; // x22
  void *v10; // x0
  void *v11; // x23
  void *v12; // x22
  void *v13; // x21
  void *v14; // x22
  __int64 v15; // x2
  void *v16; // x22
  unsigned int v17; // w23
  void *v18; // x0
  void *v19; // x22
  __int64 v20; // x2
  unsigned int v21; // w23
  void *v22; // x0
  void *v23; // x22
  unsigned int v24; // w23
  void *v25; // x22
  void *v26; // x23
  void *v27; // x24
  void *v28; // x22
  void *v29; // x23
  void *v30; // x22
  void *v31; // x23
  void *v32; // x22
  void *v33; // x23
  void *v34; // x22

  v4 = objc_retain(a3);
  v6 = -[DLWXHTTPConfig init](self, "init");
  if ( !v6 )
    goto LABEL_32;
  v7 = (void *)objc_opt_new(&OBJC_CLASS___DLWXHTTPXmuxConfig, v5);
  -[DLWXHTTPConfig setXmux:](v6, "setXmux:", v7);
  objc_release(v7);
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "obfsHost"));
  if ( objc_msgSend(v8, "length") )
  {
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "obfsHost"));
    -[DLWXHTTPConfig setHost:](v6, "setHost:", v9);
  }
  else
  {
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "peer"));
    if ( objc_msgSend(v9, "length") )
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "peer"));
    else
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "host"));
    v11 = v10;
    -[DLWXHTTPConfig setHost:](v6, "setHost:", v10);
    objc_release(v11);
  }
  objc_release(v9);
  objc_release(v8);
  -[DLWXHTTPConfig setPort:](v6, "setPort:", objc_msgSend(v4, "finalPort"));
  v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "alpns"));
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "firstObject"));
  objc_release(v12);
  if ( (unsigned int)objc_msgSend(v4, "tls") )
  {
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "alpns"));
    if ( objc_msgSend(v14, "count") != (void *)1 || (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("h2")) )
    {
      objc_release(v14);
LABEL_12:
      v15 = 2;
      goto LABEL_14;
    }
    v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "rawPublicKey"));
    v27 = objc_msgSend(v26, "length");
    objc_release(v26);
    objc_release(v14);
    if ( v27 )
      goto LABEL_12;
    if ( (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("h3")) )
      v15 = 3;
    else
      v15 = 1;
  }
  else
  {
    v15 = 1;
  }
LABEL_14:
  -[DLWXHTTPConfig setHttpVersion:](v6, "setHttpVersion:", v15);
  v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "mode"));
  v17 = (unsigned int)objc_msgSend(v16, "isEqualToString:", CFSTR("stream-one"));
  objc_release(v16);
  v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "mode"));
  v19 = v18;
  if ( !v17 )
  {
    v21 = (unsigned int)objc_msgSend(v18, "isEqualToString:", CFSTR("stream-up"));
    objc_release(v19);
    v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "mode"));
    v23 = v22;
    if ( v21 )
    {
      -[DLWXHTTPConfig setModeString:](v6, "setModeString:", v22);
      objc_release(v23);
LABEL_26:
      v20 = 1;
      goto LABEL_29;
    }
    v24 = (unsigned int)objc_msgSend(v22, "isEqualToString:", CFSTR("packet-up"));
    objc_release(v23);
    if ( v24 )
    {
      v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "mode"));
      -[DLWXHTTPConfig setModeString:](v6, "setModeString:", v25);
      objc_release(v25);
    }
    else
    {
      v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "rawPublicKey"));
      v29 = objc_msgSend(v28, "length");
      objc_release(v28);
      if ( v29 )
      {
        -[DLWXHTTPConfig setModeString:](v6, "setModeString:", CFSTR("stream-up"));
        goto LABEL_26;
      }
      -[DLWXHTTPConfig setModeString:](v6, "setModeString:", CFSTR("packet-up"));
    }
    v20 = 0;
    goto LABEL_29;
  }
  -[DLWXHTTPConfig setModeString:](v6, "setModeString:", v18);
  objc_release(v19);
  v20 = 2;
LABEL_29:
  -[DLWXHTTPConfig setMode:](v6, "setMode:", v20);
  if ( !-[DLWXHTTPConfig mode](v6, "mode") )
    -[DLWXHTTPConfig setNoGRPCHeader:](v6, "setNoGRPCHeader:", 1);
  v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "obfsParams"));
  v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v30, "options"));
  -[DLWXHTTPConfig parseOptions:](v6, "parseOptions:", v31);
  objc_release(v31);
  objc_release(v30);
  v32 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "obfsParams"));
  v33 = objc_retainAutoreleasedReturnValue(objc_msgSend(v32, "headers"));
  -[DLWXHTTPConfig parseHeaders:](v6, "parseHeaders:", v33);
  objc_release(v33);
  objc_release(v32);
  v34 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "path"));
  -[DLWXHTTPConfig parsePath:](v6, "parsePath:", v34);
  objc_release(v34);
  objc_release(v13);
LABEL_32:
  objc_release(v4);
  return v6;
}
