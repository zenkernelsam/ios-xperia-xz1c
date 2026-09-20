// -[DLWHTTP2MitmSession handleDataFrame:] @ 0x1000f30c4 size=0x458
void __cdecl -[DLWHTTP2MitmSession handleDataFrame:](DLWHTTP2MitmSession *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x23
  NSMutableDictionary *v6; // x22
  NSNumber *v7; // x24
  void *v8; // x21
  void *v9; // x22
  void *v10; // x25
  void *v11; // x24
  void *v12; // x23
  void *v13; // x24
  void *v14; // x22
  void *v15; // x23
  void *v16; // x24
  void *v17; // x24
  void *v18; // x25
  void *v19; // x26
  void *v20; // x27
  void *v21; // x22
  void *v22; // x23
  void *v23; // x24
  DLWHTTP2ProxyCoordinator *v24; // x24
  void *v25; // x25
  void *v26; // x23
  void *v27; // x24
  void *v28; // x22
  void *v29; // x23
  void *v30; // x22
  void *v31; // x23
  void *v32; // x24

  v4 = objc_retain(a3);
  v5 = objc_msgSend(v4, "streamId");
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession streamContexts](self, "streamContexts"));
  v7 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v5));
  v8 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v6, "objectForKeyedSubscript:", v7));
  objc_release(v7);
  objc_release(v6);
  if ( !v8
    || (v9 = objc_msgSend(v4, "hasFlag:", 1),
        v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "data")),
        v11 = objc_msgSend(v10, "length"),
        objc_release(v10),
        !v11)
    && ((unsigned __int8)v9 & 1) == 0 )
  {
LABEL_4:
    -[DLWHTTP2MitmSession notifyProcessData](self, "notifyProcessData");
    goto LABEL_5;
  }
  if ( (unsigned int)objc_msgSend(v8, "ruleResolved")
    && ((unsigned int)objc_msgSend(v8, "needsRequestScript") & 1) == 0
    && ((unsigned int)objc_msgSend(v8, "needsRequestRewrite") & 1) == 0 )
  {
    if ( ((unsigned int)objc_msgSend(v8, "requestForwarded") & 1) != 0 )
    {
      v24 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession coordinator](self, "coordinator"));
      v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "data"));
      -[DLWHTTP2ProxyCoordinator forwardData:forStreamId:endStream:](
        v24,
        "forwardData:forStreamId:endStream:",
        v25,
        v5,
        v9);
      objc_release(v25);
      objc_release(v24);
      if ( (_DWORD)v9 )
        objc_msgSend(v8, "setRequestEndStream:", 1);
    }
    else
    {
      if ( v11 )
      {
        v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "requestBody"));
        v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "data"));
        objc_msgSend(v26, "appendData:", v27);
        objc_release(v27);
        objc_release(v26);
      }
      if ( (_DWORD)v9 )
      {
        objc_msgSend(v8, "setRequestEndStream:", 1);
        v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "requestBody"));
        v29 = objc_msgSend(v28, "length");
        objc_release(v28);
        if ( v29 )
        {
          v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "requestBody"));
          v31 = objc_msgSend(v30, "copy");
          v32 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "request"));
          objc_msgSend(v32, "setBody:", v31);
          objc_release(v32);
          objc_release(v31);
          objc_release(v30);
        }
        -[DLWHTTP2MitmSession forwardResolvedContext:](self, "forwardResolvedContext:", v8);
      }
    }
    goto LABEL_4;
  }
  if ( v11 )
  {
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "requestBody"));
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "data"));
    objc_msgSend(v12, "appendData:", v13);
    objc_release(v13);
    objc_release(v12);
  }
  if ( (_DWORD)v9 )
  {
    objc_msgSend(v8, "setRequestEndStream:", 1);
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "requestBody"));
    v15 = objc_msgSend(v14, "copy");
    v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "request"));
    objc_msgSend(v16, "setBody:", v15);
    objc_release(v16);
    goto LABEL_13;
  }
  if ( !(unsigned int)objc_msgSend(v8, "needsRequestScript") )
    goto LABEL_21;
  v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "requestScript"));
  if ( !(unsigned int)objc_msgSend(v14, "requiresBody") )
  {
LABEL_14:
    objc_release(v14);
LABEL_21:
    if ( !(unsigned int)objc_msgSend(v8, "ruleResolved") || !(unsigned int)objc_msgSend(v8, "requestEndStream") )
      goto LABEL_5;
    goto LABEL_23;
  }
  v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "requestScript"));
  if ( !objc_msgSend(v15, "maxSize") )
  {
LABEL_13:
    objc_release(v15);
    goto LABEL_14;
  }
  v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "requestBody"));
  v18 = objc_msgSend(v17, "length");
  v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "requestScript"));
  v20 = objc_msgSend(v19, "maxSize");
  objc_release(v19);
  objc_release(v17);
  objc_release(v15);
  objc_release(v14);
  if ( v18 <= v20 )
    goto LABEL_21;
  v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "requestBody"));
  v22 = objc_msgSend(v21, "copy");
  v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "request"));
  objc_msgSend(v23, "setBody:", v22);
  objc_release(v23);
  objc_release(v22);
  objc_release(v21);
  objc_msgSend(v8, "setNeedsRequestScript:", 0);
  if ( !(unsigned int)objc_msgSend(v8, "ruleResolved") )
    goto LABEL_5;
LABEL_23:
  if ( ((unsigned int)objc_msgSend(v8, "requestForwarded") & 1) == 0 )
    -[DLWHTTP2MitmSession forwardResolvedContext:](self, "forwardResolvedContext:", v8);
LABEL_5:
  objc_release(v8);
  objc_release(v4);
}