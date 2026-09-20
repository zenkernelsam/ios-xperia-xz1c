// -[DLWHTTP2FrameCodec sendFrame:] @ 0x1000ecdec
void __cdecl -[DLWHTTP2FrameCodec sendFrame:](DLWHTTP2FrameCodec *self, SEL a2, id a3)
{
  id v3; // x19
  void *v4; // x21
  char *v5; // x22
  void *v6; // x21
  char *v7; // x0
  int v8; // w20
  char *v9; // x23
  char *v10; // x24
  void *v11; // x27
  void *v12; // x26
  void *v13; // x28
  const char *v14; // x0
  const char *v15; // x27
  void *v16; // x28
  const char *v17; // x0
  const char *v18; // x21
  size_t v19; // x0
  void *v20; // x21
  void *v21; // x24
  void *v22; // x21
  _BOOL4 v23; // w23
  __int64 v24; // x1
  void *v25; // x0
  void *v26; // x23
  _QWORD *v27; // x25
  DLWHTTP2FrameCodec *v28; // x20
  NSMutableDictionary *pendingDataFrames; // x21
  NSNumber *v30; // x24
  __int64 v31; // x1
  void *v32; // x21
  void *v33; // x21
  unsigned __int64 v34; // x24
  void *v35; // x26
  unsigned int v36; // w0
  DLWHTTP2FrameCodec *v37; // x21
  nghttp2_session *v38; // x0
  nghttp2_session **p_session; // x20
  nghttp2_session *session; // t1
  __int64 v41; // x2
  unsigned int v42; // w0
  unsigned int v43; // w22
  NSMutableDictionary *v44; // x21
  NSNumber *v45; // x22
  NSMutableDictionary *v46; // x21
  NSNumber *v47; // x22
  NSMutableDictionary *v48; // x20
  NSNumber *v49; // x21
  void *v50; // x21
  void *v51; // [xsp+8h] [xbp-78h]
  char *v52; // [xsp+10h] [xbp-70h]
  _QWORD v54[2]; // [xsp+20h] [xbp-60h] BYREF

  v3 = objc_retain(a3);
  if ( (unsigned int)objc_msgSend(v3, "type") != 1 )
  {
    v21 = 0;
    v8 = 0;
    v5 = 0;
LABEL_20:
    v52 = 0;
    goto LABEL_21;
  }
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "headers"));
  v5 = (char *)objc_msgSend(v4, "count");
  objc_release(v4);
  if ( !v5 )
  {
    v21 = 0;
    v8 = 0;
    goto LABEL_20;
  }
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "headers"));
  v5 = (char *)objc_msgSend(v6, "count");
  objc_release(v6);
  v7 = (char *)calloc((size_t)v5, 0x28u);
  v52 = v7;
  if ( !v5 )
  {
    v21 = 0;
    v8 = 0;
    goto LABEL_21;
  }
  LOBYTE(v8) = 0;
  v51 = 0;
  v9 = 0;
  v10 = v7 + 16;
  do
  {
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "headers"));
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "objectAtIndexedSubscript:", v9));
    objc_release(v11);
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "name"));
    v14 = (const char *)objc_msgSend(objc_retainAutorelease(v13), "UTF8String");
    if ( v14 )
      v15 = v14;
    else
      v15 = "";
    objc_release(v13);
    v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "value"));
    v17 = (const char *)objc_msgSend(objc_retainAutorelease(v16), "UTF8String");
    if ( v17 )
      v18 = v17;
    else
      v18 = "";
    objc_release(v16);
    *((_QWORD *)v10 - 2) = v15;
    v19 = strlen(v15);
    *((_QWORD *)v10 - 1) = v18;
    *(_QWORD *)v10 = v19;
    *((_QWORD *)v10 + 1) = strlen(v18);
    v10[16] = 0;
    if ( (v8 & 1) == 0 )
    {
      if ( strcmp(v15, "content-length") )
      {
        v8 = 0;
        goto LABEL_16;
      }
      v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "value"));
      v51 = objc_msgSend(v20, "longLongValue");
      objc_release(v20);
    }
    v8 = 1;
LABEL_16:
    objc_release(v12);
    ++v9;
    v10 += 40;
  }
  while ( v5 != v9 );
  v21 = v51;
LABEL_21:
  if ( (unsigned int)objc_msgSend(v3, "type") == 1 )
  {
    v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "data"));
    v23 = objc_msgSend(v22, "length") == 0;
    objc_release(v22);
    if ( (v23 & ~v8 & 1) == 0 )
    {
      v25 = (void *)objc_opt_new(&OBJC_CLASS___DLWHTTP2DataBuffer, v24);
      v26 = v25;
      if ( v8 )
      {
        objc_msgSend(v25, "setExpectedTotalBytes:", v21);
      }
      else if ( ((unsigned int)objc_msgSend(v3, "hasFlag:", 1) & 1) == 0 )
      {
        objc_msgSend(v26, "setDeferred:", 1);
      }
      v33 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "data"));
      objc_msgSend(v26, "appendData:", v33);
      objc_release(v33);
      v28 = self;
      goto LABEL_34;
    }
  }
  if ( (unsigned int)objc_msgSend(v3, "type") )
  {
    v27 = 0;
    v26 = 0;
    v28 = self;
    goto LABEL_35;
  }
  v28 = self;
  pendingDataFrames = self->_pendingDataFrames;
  v30 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", objc_msgSend(v3, "streamId")));
  v26 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](pendingDataFrames, "objectForKeyedSubscript:", v30));
  objc_release(v30);
  if ( v26 )
  {
    v32 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "data"));
    objc_msgSend(v26, "appendData:", v32);
    objc_release(v32);
    if ( (unsigned int)objc_msgSend(v3, "hasFlag:", 1) )
      objc_msgSend(v26, "setDeferred:", 0);
    nghttp2_session_resume_data((__int64)self->_session, (__int64)objc_msgSend(v3, "streamId"));
LABEL_55:
    -[DLWHTTP2FrameCodec sendSession](v28, "sendSession");
    goto LABEL_57;
  }
  v26 = (void *)objc_opt_new(&OBJC_CLASS___DLWHTTP2DataBuffer, v31);
  v50 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "data"));
  objc_msgSend(v26, "appendData:", v50);
  objc_release(v50);
  if ( (unsigned int)objc_msgSend(v3, "hasLength") )
    objc_msgSend(v26, "setExpectedTotalBytes:", objc_msgSend(v3, "length"));
LABEL_34:
  v54[0] = v26;
  v54[1] = sub_1000ED354;
  v27 = v54;
LABEL_35:
  v34 = (unsigned __int64)objc_msgSend(v3, "streamId");
  v35 = objc_msgSend(v3, "flags");
  v36 = (unsigned int)objc_msgSend(v3, "type");
  if ( v36 )
  {
    if ( v36 == 1 )
    {
      v37 = v28;
      session = v28->_session;
      p_session = &v28->_session;
      v38 = session;
      if ( *((_BYTE *)p_session + 24) )
        v41 = (unsigned int)v34;
      else
        v41 = 0xFFFFFFFFLL;
      v42 = nghttp2_submit_headers(v38, v35, v41, 0, v52, v5, 0);
      v43 = v42;
      if ( (v42 & 0x80000000) == 0 )
      {
        if ( v37->_isServer )
          v34 = (unsigned int)v34;
        else
          v34 = v42;
      }
      if ( v26 )
      {
        v44 = self->_pendingDataFrames;
        v45 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v34));
        -[NSMutableDictionary setObject:forKeyedSubscript:](v44, "setObject:forKeyedSubscript:", v26, v45);
        objc_release(v45);
        goto LABEL_49;
      }
      goto LABEL_50;
    }
    v43 = 0;
  }
  else
  {
    if ( v26 )
    {
      v46 = v28->_pendingDataFrames;
      v47 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v34));
      -[NSMutableDictionary setObject:forKeyedSubscript:](v46, "setObject:forKeyedSubscript:", v26, v47);
      objc_release(v47);
    }
    p_session = &v28->_session;
LABEL_49:
    v43 = nghttp2_submit_data2(*p_session, v35, v34, v27);
LABEL_50:
    v28 = self;
  }
  if ( v52 )
    free(v52);
  if ( (v43 & 0x80000000) == 0 )
    goto LABEL_55;
  v48 = v28->_pendingDataFrames;
  v49 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v34));
  -[NSMutableDictionary removeObjectForKey:](v48, "removeObjectForKey:", v49);
  objc_release(v49);
LABEL_57:
  objc_release(v26);
  objc_release(v3);
}
