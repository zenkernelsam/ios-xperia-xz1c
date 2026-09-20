// -[DLWHTTPBackend backendWritePlainData:] @ 0x10017cd7c size=0x308
id __cdecl -[DLWHTTPBackend backendWritePlainData:](DLWHTTPBackend *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned int v5; // w23
  NSString *v6; // x0
  NSString *v7; // x22
  NSString *v8; // x0
  NSString *v9; // x20
  DLWServer *v10; // x21
  __int64 v11; // x22
  __CFString *v12; // x21
  char *v13; // x24
  char *v14; // x8
  char *i; // x22
  int v16; // w9
  char v18; // t1
  bool v19; // zf
  char *v21; // x23
  char *v22; // x23
  char *v23; // x0
  char *v24; // x22
  char *v25; // x0
  char *v26; // x0
  NSData *v27; // x22
  __int64 v29; // [xsp+8h] [xbp-68h]
  __int128 v30; // [xsp+10h] [xbp-60h] BYREF
  __int128 v31; // [xsp+20h] [xbp-50h]
  char *__s1; // [xsp+30h] [xbp-40h]

  v4 = objc_retain(a3);
  v5 = -[DLWBackend port](self, "port");
  v6 = objc_retainAutoreleasedReturnValue(-[DLWBackend host](self, "host"));
  v7 = v6;
  if ( v5 == 80 )
    v8 = +[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("http://%@/"), v6, v29);
  else
    v8 = +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("http://%@:%hu/"),
           v6,
           -[DLWBackend port](self, "port"));
  v9 = objc_retainAutoreleasedReturnValue(v8);
  objc_release(v7);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v11 = *(_QWORD *)-[DLWServer settings](v10, "settings");
  objc_release(v10);
  if ( v11 )
    v12 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("\r\nProxy-Authorization: Basic %s\r\nProxy-Connection: Keep-Alive"),
              v11));
  else
    v12 = CFSTR("\r\nProxy-Connection: Keep-Alive");
  __s1 = 0;
  v30 = 0u;
  v31 = 0u;
  sub_1000C14E4(
    &v30,
    (char *)-[NSString length](v9, "length")
  + (unsigned __int64)-[__CFString length](v12, "length")
  + (_QWORD)objc_msgSend(v4, "length"));
  sub_1000C174C(&v30, objc_msgSend(objc_retainAutorelease(v4), "bytes"), objc_msgSend(v4, "length"));
  v13 = __s1;
  v14 = (char *)objc_msgSend(v4, "length") + (_QWORD)v13;
  for ( i = v13; ; ++i )
  {
    v16 = (unsigned __int8)*i;
    if ( v16 == 9 )
      break;
    if ( v16 == 32 || i >= v14 )
      break;
    ++v13;
  }
  while ( 1 )
  {
    v19 = (unsigned __int8)v16 == 32 || (unsigned __int8)v16 == 9;
    if ( !v19 || i >= v14 )
      break;
    v18 = *++i;
    LOBYTE(v16) = v18;
    ++v13;
  }
  if ( strncasecmp(i, "http://", 7u) )
  {
    v21 = (char *)-[NSString length](v9, "length") - (*i == 47);
    memmove(&v21[(_QWORD)i], i, &__s1[v31] - v13);
    memmove(i, -[NSString UTF8String](objc_retainAutorelease(v9), "UTF8String"), (size_t)v21);
    *(_QWORD *)&v31 = &v21[v31];
  }
  v22 = __s1;
  v23 = strstr(__s1, "\r\n\r\n");
  if ( v23 || (v23 = strstr(v22, "\r\n")) != 0 )
  {
    v24 = v23;
    v25 = (char *)-[__CFString length](v12, "length");
    memmove(&v25[(_QWORD)v24], v24, (size_t)&__s1[v31 - (_QWORD)v24]);
    memmove(
      v24,
      -[__CFString UTF8String](objc_retainAutorelease(v12), "UTF8String"),
      (size_t)-[__CFString length](v12, "length"));
    v26 = (char *)-[__CFString length](v12, "length");
    v22 = __s1;
    *(_QWORD *)&v31 = &v26[v31];
  }
  v27 = objc_retainAutoreleasedReturnValue(
          +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
            &OBJC_CLASS___NSData,
            "dataWithBytesNoCopy:length:freeWhenDone:",
            v22));
  objc_release(v12);
  objc_release(v9);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v27);
}