// -[DLWTUICSession sendAuthenticate] @ 0x10009a090 size=0x304
bool __cdecl -[DLWTUICSession sendAuthenticate](DLWTUICSession *self, SEL a2)
{
  DLWServer *v3; // x20
  NSString *v4; // x22
  char *v5; // x21
  size_t v6; // x22
  signed __int64 v7; // x20
  double v8; // d0
  __int64 v9; // x3
  __int64 v10; // x4
  __int64 v11; // x5
  __int64 v12; // x6
  __int64 v13; // x7
  NSData *v14; // x21
  unsigned __int8 v15; // w19
  NSData *v16; // x0
  DLWServer *v17; // x23
  NSString *v18; // x24
  const char *v19; // x25
  __int64 v20; // x21
  NSData *v21; // x22
  __int64 v22; // x0
  __int64 v23; // x20
  DLWLogger *v24; // x21
  NSString *v25; // x19
  __int64 v27; // [xsp+0h] [xbp-800h]
  __int64 v28; // [xsp+8h] [xbp-7F8h]
  __int64 v29; // [xsp+10h] [xbp-7F0h]
  __int128 v30; // [xsp+18h] [xbp-7E8h] BYREF
  __int64 v31[19]; // [xsp+28h] [xbp-7D8h] BYREF
  __int128 v32; // [xsp+C0h] [xbp-740h]
  __int128 v33; // [xsp+D0h] [xbp-730h]
  __int128 v34; // [xsp+E0h] [xbp-720h]
  __int128 v35; // [xsp+F0h] [xbp-710h]
  __int128 v36; // [xsp+100h] [xbp-700h]
  __int128 v37; // [xsp+110h] [xbp-6F0h]
  __int16 v38; // [xsp+120h] [xbp-6E0h]
  char v39; // [xsp+122h] [xbp-6DEh]
  __int128 v40; // [xsp+128h] [xbp-6D8h]
  __int128 v41; // [xsp+138h] [xbp-6C8h]
  __int128 v42; // [xsp+148h] [xbp-6B8h]
  __int128 v43; // [xsp+158h] [xbp-6A8h]
  __int64 v44; // [xsp+168h] [xbp-698h]
  __int128 v45; // [xsp+170h] [xbp-690h]
  __int128 v46; // [xsp+180h] [xbp-680h]
  char v47; // [xsp+190h] [xbp-670h]
  char v48; // [xsp+191h] [xbp-66Fh]
  __int64 v49; // [xsp+198h] [xbp-668h]
  __int64 v50; // [xsp+1A0h] [xbp-660h]
  __int64 v51; // [xsp+1A8h] [xbp-658h]
  __int128 v52; // [xsp+1B0h] [xbp-650h]
  __int16 v53; // [xsp+796h] [xbp-6Ah] BYREF
  __int64 v54; // [xsp+798h] [xbp-68h] BYREF

  if ( !self->conn )
    return 0;
  if ( -[DLWTUICSession authenticateStreamId](self, "authenticateStreamId") != -1 )
    goto LABEL_3;
  *(_QWORD *)&v30 = -1;
  v22 = ngtcp2_conn_open_uni_stream(self->conn, &v30, 0);
  if ( (_DWORD)v22 )
  {
    v23 = v22;
    self->lastError = v22;
    if ( byte_100804E10 == 1 )
    {
      v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v25 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v24,
        "log:format:",
        0,
        CFSTR("tuic session <%@> ngtcp2_conn_open_uni_stream => %s"),
        v25,
        ngtcp2_strerror(v23));
      objc_release(v25);
      objc_release(v24);
    }
    return 0;
  }
  -[DLWTUICSession setAuthenticateStreamId:](self, "setAuthenticateStreamId:", (_QWORD)v30);
LABEL_3:
  v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer password](v3, "password"));
  v5 = -[NSString UTF8String](objc_retainAutorelease(v4), "UTF8String");
  objc_release(v4);
  objc_release(v3);
  v6 = strlen(v5);
  v7 = -[DLWTUICSession authenticateStreamId](self, "authenticateStreamId");
  if ( -[DLWTUICSession version](self, "version") == 5 || !-[DLWTUICSession version](self, "version") )
  {
    v17 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v18 = objc_retainAutoreleasedReturnValue(-[DLWServer user](v17, "user"));
    v19 = -[NSString UTF8String](objc_retainAutorelease(v18), "UTF8String");
    objc_release(v18);
    objc_release(v17);
    LOWORD(v30) = -[DLWTUICSession version](self, "version");
    uuid_parse(v19, (unsigned __int8 *)&v30 + 2);
    sub_10036A9E0(self->ssl, (char *)v31 + 2, 32, (char *)&v30 + 2, 16, v5, v6, 1);
    v20 = 2 * (unsigned int)(-[DLWTUICSession version](self, "version") == 5);
    v21 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v30, 50));
    v15 = -[DLWTUICSession sendData:streamId:flags:](self, "sendData:streamId:flags:", v21, v7, v20) > 0;
    v16 = v21;
  }
  else
  {
    v53 = 4;
    v8 = blake3_hasher_init((__int64)&v30);
    blake3_hasher_update(
      &v30,
      v5,
      v6,
      v9,
      v10,
      v11,
      v12,
      v13,
      v27,
      v28,
      v29,
      v30,
      *((__int64 *)&v30 + 1),
      v31[0],
      v31[1],
      v31[2],
      v31[3],
      (char *)v31[4],
      v31[5],
      v31[6],
      v31[7],
      v31[8],
      v31[9],
      v31[10],
      v31[11],
      v31[12],
      v31[13],
      v31[14],
      v31[15],
      v31[16],
      v31[17],
      v31[18],
      v32,
      v33,
      *(int8x8_t *)&v8,
      v34,
      v35,
      v36,
      v37,
      v38,
      v39,
      v40,
      v41,
      v42,
      v43,
      v44,
      v45,
      v46,
      v47,
      v48,
      v49,
      v50,
      v51,
      v52);
    blake3_hasher_finalize((__int64)&v30, (__int64)&v54, 32);
    v14 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v53, 34));
    v15 = -[DLWTUICSession sendFinWithData:streamId:](self, "sendFinWithData:streamId:", v14, v7);
    v16 = v14;
  }
  objc_release(v16);
  return v15;
}