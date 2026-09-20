// -[DLWScriptStream httpResponseWithCode:contentType:body:contentLength:] @ 0x1000bcd2c
id __cdecl -[DLWScriptStream httpResponseWithCode:contentType:body:contentLength:](
        DLWScriptStream *self,
        SEL a2,
        int a3,
        int a4,
        const void *a5,
        unsigned __int64 a6)
{
  const char *v9; // x8
  const char *v10; // x23
  tm *v11; // x22
  size_t v12; // x24
  __int64 v13; // x25
  const void **v14; // x28
  size_t v15; // x26
  char *v16; // x21
  char *v17; // x8
  char *v18; // x23
  __int64 v19; // x0
  char *v20; // x23
  char *v21; // x23
  __int64 v22; // x9
  __int64 v23; // x22
  time_t v25; // [xsp+38h] [xbp-58h] BYREF

  v9 = "200 OK";
  if ( a3 == 405 )
    v9 = "405 Not Allowed";
  if ( a3 == 404 )
    v10 = "404 Not Found";
  else
    v10 = v9;
  v25 = time(0);
  v11 = gmtime(&v25);
  v12 = strlen(v10);
  v13 = sub_1000A52C0(a6);
  v14 = (const void **)((char *)&unk_10071AA58 + 16 * (unsigned int)a4);
  v15 = (size_t)*v14;
  v16 = (char *)malloc((size_t)*v14 + a6 + v13 + v12 + 103);
  v16[8] = 32;
  *(_QWORD *)v16 = *(_QWORD *)"HTTP/1.1 ";
  memcpy(v16 + 9, v10, v12);
  v17 = &v16[v12 + 9];
  *((_WORD *)v17 + 8) = 8250;
  *(_OWORD *)v17 = *(_OWORD *)"\r\nContent-Length: ";
  v18 = v17 + 18;
  v19 = sub_1000A5490(v17 + 18, a6, v13);
  *(_OWORD *)&v18[v19] = *(_OWORD *)"\r\nContent-Type: ";
  v20 = &v18[v19 + 16];
  memcpy(v20, v14[1], v15);
  v21 = &v20[v15];
  *(_QWORD *)v21 = 0x203A657461440A0DLL;
  v22 = (__int64)&v21[snprintf(
                        v21 + 8,
                        0x1Eu,
                        "%s, %02d %s %d %02d:%02d:%02d GMT",
                        off_10071AAA8[v11->tm_wday],
                        v11->tm_mday,
                        off_10071AAE0[v11->tm_mon],
                        v11->tm_year + 1900,
                        v11->tm_hour,
                        v11->tm_min,
                        v11->tm_sec)
                    + 8];
  qmemcpy((void *)v22, "\r\nConnection: close\r\n\r\n", 23);
  v23 = v22 + 23;
  if ( a6 )
  {
    memcpy((void *)(v22 + 23), a5, a6);
    v23 += a6;
  }
  return objc_autoreleaseReturnValue(
           objc_retainAutoreleasedReturnValue(
             +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
               &OBJC_CLASS___NSData,
               "dataWithBytesNoCopy:length:freeWhenDone:",
               v16,
               v23 - (_QWORD)v16,
               1)));
}
