// -[DLWXHTTPSocket paddingUrlDataWithPath:length1:length2:] @ 0x100034508
id __cdecl -[DLWXHTTPSocket paddingUrlDataWithPath:length1:length2:](
        DLWXHTTPSocket *self,
        SEL a2,
        id a3,
        unsigned int *a4,
        unsigned int *a5)
{
  id v7; // x22
  DLWXHTTPConfig *v8; // x21
  NSString *v9; // x25
  const char *v10; // x20
  const char *v11; // x21
  DLWXHTTPConfig *v12; // x25
  NSString *v13; // x26
  const char *v14; // x19
  size_t v15; // x27
  size_t v16; // x26
  size_t v17; // x25
  DLWXHTTPConfig *v18; // x19
  DLWXHTTPRangeConfig *v19; // x22
  unsigned int v20; // w28
  DLWXHTTPConfig *v21; // x19
  DLWXHTTPRangeConfig *v22; // x22
  unsigned int v23; // w23
  size_t v24; // x19
  size_t v25; // x24
  _QWORD *v26; // x23
  char *v27; // x20
  const char *v28; // x8
  const char *__src; // [xsp+0h] [xbp-60h]

  v7 = objc_retain(a3);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig host](v8, "host"));
  v10 = -[NSString UTF8String](objc_retainAutorelease(v9), "UTF8String");
  objc_release(v9);
  objc_release(v8);
  v11 = (const char *)objc_msgSend(objc_retainAutorelease(v7), "UTF8String");
  objc_release(v7);
  v12 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  v13 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig query](v12, "query"));
  v14 = -[NSString UTF8String](objc_retainAutorelease(v13), "UTF8String");
  objc_release(v13);
  objc_release(v12);
  v15 = strlen(v10);
  v16 = strlen(v11);
  __src = v14;
  v17 = strlen(v14);
  v18 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  v19 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xPaddingBytes](v18, "xPaddingBytes"));
  v20 = -[DLWXHTTPRangeConfig rand](v19, "rand");
  objc_release(v19);
  objc_release(v18);
  if ( a4 )
    *a4 = v20;
  if ( a5 )
  {
    v21 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config", __src));
    v22 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xPaddingBytes](v21, "xPaddingBytes"));
    v23 = -[DLWXHTTPRangeConfig rand](v22, "rand");
    objc_release(v22);
    objc_release(v21);
    *a5 = v23;
  }
  else
  {
    v23 = 0;
  }
  if ( v20 <= v23 )
    v24 = v23;
  else
    v24 = v20;
  v25 = v15 + v16 + v17 + v24;
  v26 = malloc(v25 + 19);
  *v26 = 0x2F2F3A7370747468LL;
  memcpy(v26 + 1, v10, v15);
  memcpy((char *)v26 + v15 + 8, v11, v16);
  v27 = (char *)v26 + v15 + v16 + 8;
  if ( v17 )
  {
    memcpy((char *)v26 + v15 + v16 + 8, __src, v17);
    v27 += v17;
    *(_DWORD *)(v27 + 7) = 1030188649;
    v28 = "&x_padding=";
  }
  else
  {
    *(_DWORD *)(v27 + 7) = 1030188649;
    v28 = "?x_padding=";
  }
  *(_QWORD *)v27 = *(_QWORD *)v28;
  memset(v27 + 11, 88, v24);
  return +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
           &OBJC_CLASS___NSData,
           "dataWithBytesNoCopy:length:freeWhenDone:",
           v26,
           v25 + 19,
           1);
}
