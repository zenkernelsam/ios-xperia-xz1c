// -[DLWHTTP3Session submitPayload:withStreamId:] @ 0x100057f58 size=0x348
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP3Session submitPayload:withStreamId:](DLWHTTP3Session *self, SEL a2, id a3, unsigned int a4)
{
  __int64 v4; // x22
  id v6; // x19
  NSMutableDictionary *v7; // x23
  NSNumber *v8; // x24
  void *v9; // x20
  void *v10; // x23
  __int64 stream_user_data; // x0
  unsigned int v12; // w8
  unsigned __int16 v13; // w24
  uint32_t v14; // w25
  NSData *v15; // x0
  NSData *v16; // x24
  NSMutableData *v17; // x26
  NSArray *v18; // x25
  DLWLogger *v19; // x22
  NSString *v20; // x21
  void *v21; // x0
  _QWORD *v22; // x2
  id *v23; // x2
  DLWHTTP3WritePacket *v24; // x22
  id v25; // [xsp+10h] [xbp-A0h] BYREF
  _QWORD v26[2]; // [xsp+18h] [xbp-98h] BYREF
  _BYTE v27[11]; // [xsp+2Dh] [xbp-83h] BYREF
  id v28; // [xsp+38h] [xbp-78h] BYREF
  _QWORD v29[2]; // [xsp+40h] [xbp-70h] BYREF
  _QWORD v30[3]; // [xsp+50h] [xbp-60h] BYREF

  v4 = *(_QWORD *)&a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTPSession map](self, "map"));
  v8 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v4));
  v9 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v7, "objectForKeyedSubscript:", v8));
  objc_release(v8);
  objc_release(v7);
  if ( v9 )
  {
    v10 = objc_msgSend(v9, "longLongValue");
    if ( -[DLWHTTPSession padding](self, "padding") )
    {
      stream_user_data = ngtcp2_conn_get_stream_user_data(self->conn, v10);
      if ( stream_user_data )
      {
        v12 = *(unsigned __int8 *)(stream_user_data + 30);
        if ( v12 <= 7 )
        {
          *(_BYTE *)(stream_user_data + 30) = v12 + 1;
          v13 = (unsigned __int16)objc_msgSend(v6, "length");
          v14 = arc4random_uniform(0x100u);
          v27[0] = HIBYTE(v13);
          v27[1] = v13;
          v27[2] = v14;
          v15 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v27, 3));
          v16 = v15;
          if ( v14 )
          {
            v17 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", v14));
            arc4random_buf(-[NSMutableData mutableBytes](objc_retainAutorelease(v17), "mutableBytes"), v14);
            v30[0] = v16;
            v30[1] = v6;
            v30[2] = v17;
            v18 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v30, 3));
            objc_release(v17);
LABEL_12:
            objc_release(v16);
LABEL_16:
            v24 = -[DLWHTTP3WritePacket initWithBuffers:streamId:frameId:](
                    objc_alloc(&OBJC_CLASS___DLWHTTP3WritePacket),
                    "initWithBuffers:streamId:frameId:",
                    v18,
                    v4,
                    v10);
            -[NSMutableArray addObject:](self->writeQueue, "addObject:", v24);
            -[DLWHTTP3Session maybeDequeueWrite](self, "maybeDequeueWrite");
            objc_release(v24);
            v21 = v18;
            goto LABEL_17;
          }
          v29[0] = v15;
          v29[1] = v6;
          v22 = v29;
LABEL_11:
          v18 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v22, 2));
          goto LABEL_12;
        }
      }
      v28 = v6;
      v23 = &v28;
    }
    else
    {
      if ( -[DLWHTTPSession grpc](self, "grpc") )
      {
        v16 = objc_retainAutoreleasedReturnValue(
                +[NSData dataWithBytes:length:](
                  &OBJC_CLASS___NSData,
                  "dataWithBytes:length:",
                  v27,
                  sub_1001BAB70(v27, objc_msgSend(v6, "length"))));
        v26[0] = v16;
        v26[1] = v6;
        v22 = v26;
        goto LABEL_11;
      }
      v25 = v6;
      v23 = &v25;
    }
    v18 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v23, 1));
    goto LABEL_16;
  }
  if ( byte_100804E10 == 1 )
  {
    v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v20 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](
      v19,
      "log:format:",
      0,
      CFSTR("http3 session <%@> submit payload with invalid frame id"),
      v20);
    objc_release(v20);
    v21 = v19;
LABEL_17:
    objc_release(v21);
  }
  objc_release(v9);
  objc_release(v6);
}