// -[DLWHTTP2FrameCodec submitRequest:] @ 0x1000ed430
int __cdecl -[DLWHTTP2FrameCodec submitRequest:](DLWHTTP2FrameCodec *self, SEL a2, id a3)
{
  id v4; // x0
  void *v5; // x19
  void *v6; // x22
  char *v7; // x21
  char *v8; // x0
  int v9; // w23
  char *v10; // x24
  char *v11; // x20
  void *v12; // x27
  void *v13; // x26
  void *v14; // x28
  const char *v15; // x0
  const char *v16; // x27
  void *v17; // x28
  const char *v18; // x0
  const char *v19; // x22
  size_t v20; // x0
  void *v21; // x22
  __int64 v22; // x21
  unsigned int v23; // w25
  void *v24; // x24
  void *v25; // x26
  __int64 v26; // x1
  _QWORD *v27; // x4
  void *v28; // x24
  DLWHTTP2FrameCodec *v29; // x20
  char *v30; // x23
  void *v31; // x0
  void *v32; // x22
  NSMutableDictionary *pendingDataFrames; // x22
  NSNumber *v34; // x23
  char *v36; // [xsp+8h] [xbp-78h]
  DLWHTTP2FrameCodec *v37; // [xsp+10h] [xbp-70h]
  void *v38; // [xsp+18h] [xbp-68h]
  _QWORD v39[2]; // [xsp+20h] [xbp-60h] BYREF

  v4 = objc_retain(a3);
  v5 = v4;
  if ( self->_isServer || (unsigned int)objc_msgSend(v4, "type") != 1 )
  {
    LODWORD(v22) = -1;
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "headers"));
    v7 = (char *)objc_msgSend(v6, "count");
    objc_release(v6);
    v8 = (char *)calloc((size_t)v7, 0x28u);
    v36 = v8;
    v37 = self;
    if ( v7 )
    {
      LOBYTE(v9) = 0;
      v38 = 0;
      v10 = 0;
      v11 = v8 + 16;
      while ( 1 )
      {
        v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "headers"));
        v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "objectAtIndexedSubscript:", v10));
        objc_release(v12);
        v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "name"));
        v15 = (const char *)objc_msgSend(objc_retainAutorelease(v14), "UTF8String");
        if ( v15 )
          v16 = v15;
        else
          v16 = "";
        objc_release(v14);
        v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "value"));
        v18 = (const char *)objc_msgSend(objc_retainAutorelease(v17), "UTF8String");
        if ( v18 )
          v19 = v18;
        else
          v19 = "";
        objc_release(v17);
        *((_QWORD *)v11 - 2) = v16;
        v20 = strlen(v16);
        *((_QWORD *)v11 - 1) = v19;
        *(_QWORD *)v11 = v20;
        *((_QWORD *)v11 + 1) = strlen(v19);
        v11[16] = 0;
        if ( (v9 & 1) != 0 )
          goto LABEL_15;
        if ( !strcmp(v16, "content-length") )
          break;
        v9 = 0;
LABEL_16:
        objc_release(v13);
        ++v10;
        v11 += 40;
        if ( v7 == v10 )
          goto LABEL_20;
      }
      v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "value"));
      v38 = objc_msgSend(v21, "longLongValue");
      objc_release(v21);
LABEL_15:
      v9 = 1;
      goto LABEL_16;
    }
    v38 = 0;
    v9 = 0;
LABEL_20:
    v23 = (unsigned int)objc_msgSend(v5, "hasFlag:", 1);
    v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "data"));
    v25 = objc_msgSend(v24, "length");
    objc_release(v24);
    if ( v25 || ((v9 ^ 1 | v23) & 1) == 0 )
    {
      v31 = (void *)objc_opt_new(&OBJC_CLASS___DLWHTTP2DataBuffer, v26);
      v28 = v31;
      if ( v9 )
      {
        objc_msgSend(v31, "setExpectedTotalBytes:", v38);
        v30 = v36;
        v29 = v37;
      }
      else
      {
        v30 = v36;
        v29 = v37;
        if ( (v23 & 1) == 0 )
          objc_msgSend(v31, "setDeferred:", 1);
      }
      v32 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "data"));
      objc_msgSend(v28, "appendData:", v32);
      objc_release(v32);
      v39[0] = v28;
      v39[1] = sub_1000ED354;
      v27 = v39;
    }
    else
    {
      v27 = 0;
      v28 = 0;
      v30 = v36;
      v29 = v37;
    }
    v22 = nghttp2_submit_request2(v29->_session, 0, v30, v7, v27, 0);
    free(v30);
    if ( (v22 & 0x80000000) != 0 )
    {
      LODWORD(v22) = -1;
    }
    else
    {
      if ( v28 )
      {
        pendingDataFrames = v29->_pendingDataFrames;
        v34 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v22));
        -[NSMutableDictionary setObject:forKeyedSubscript:](pendingDataFrames, "setObject:forKeyedSubscript:", v28, v34);
        objc_release(v34);
      }
      -[DLWHTTP2FrameCodec sendSession](v29, "sendSession");
    }
    objc_release(v28);
  }
  objc_release(v5);
  return v22;
}
