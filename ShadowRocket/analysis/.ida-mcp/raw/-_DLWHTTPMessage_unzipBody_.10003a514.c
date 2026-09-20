// -[DLWHTTPMessage unzipBody] @ 0x10003a514
id __cdecl -[DLWHTTPMessage unzipBody](DLWHTTPMessage *self, SEL a2)
{
  id v3; // x19
  id v4; // x21
  void *v5; // x22
  void *v6; // x23
  NSMutableData *v7; // x23
  void *v8; // x0
  void *v9; // x22
  char v10; // w26
  __int64 v11; // x27
  void *i; // x28
  void *v13; // x25
  NSMutableData *v15; // x22
  unsigned __int64 v16; // x25
  char *v17; // x26
  char *v18; // x0
  char *v19; // x27
  unsigned __int8 *v20; // x8
  int v21; // t1
  DLWLogger *v22; // x28
  __int64 v23; // x0
  __int64 v24; // x28
  NSUInteger v25; // x0
  signed __int64 v26; // x8
  signed __int64 v27; // x26
  DLWLogger *v28; // x0
  DLWLogger *v29; // x23
  const __CFString *v30; // x3
  NSMutableData *v31; // x22
  NSMutableData *v32; // x20
  NSMutableData *v33; // x0
  NSMutableData *body; // x0
  char *__endptr; // [xsp+8h] [xbp-128h] BYREF
  __int128 v36; // [xsp+10h] [xbp-120h] BYREF
  __int128 v37; // [xsp+20h] [xbp-110h]
  __int128 v38; // [xsp+30h] [xbp-100h]
  __int128 v39; // [xsp+40h] [xbp-F0h]
  _BYTE v40[128]; // [xsp+50h] [xbp-E0h] BYREF

  if ( !self->_body )
    return objc_autoreleaseReturnValue(0);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTPMessage valueForHeaderField:](self, "valueForHeaderField:", CFSTR("Transfer-Encoding")));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWHTTPMessage valueForHeaderField:](self, "valueForHeaderField:", CFSTR("Content-Encoding")));
  if ( v3 )
  {
    if ( (unsigned int)objc_msgSend(v3, "containsString:", CFSTR(",")) )
    {
      v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "stringByReplacingOccurrencesOfString:withString:", CFSTR(" "), &stru_100735290));
      v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "componentsSeparatedByString:", CFSTR(",")));
      objc_release(v5);
      v38 = 0u;
      v39 = 0u;
      v36 = 0u;
      v37 = 0u;
      v7 = objc_retain(v6);
      v8 = -[NSMutableData countByEnumeratingWithState:objects:count:](
             v7,
             "countByEnumeratingWithState:objects:count:",
             &v36,
             v40,
             16);
      if ( !v8 )
      {
        objc_release(v7);
LABEL_45:
        objc_release(v7);
        goto LABEL_46;
      }
      v9 = v8;
      v10 = 0;
      v11 = *(_QWORD *)v37;
      do
      {
        for ( i = 0; i != v9; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v37 != v11 )
            objc_enumerationMutation(v7);
          v13 = *(void **)(*((_QWORD *)&v36 + 1) + 8LL * (_QWORD)i);
          if ( ((unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("chunked")) & 1) != 0 )
          {
            v10 = 1;
          }
          else if ( !v4 )
          {
            v4 = objc_retain(v13);
          }
        }
        v9 = -[NSMutableData countByEnumeratingWithState:objects:count:](
               v7,
               "countByEnumeratingWithState:objects:count:",
               &v36,
               v40,
               16);
      }
      while ( v9 );
      objc_release(v7);
      objc_release(v7);
      if ( (v10 & 1) == 0 )
        goto LABEL_46;
    }
    else if ( ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("chunked")) & 1) == 0 )
    {
      if ( !v4 )
        v4 = objc_retain(v3);
LABEL_47:
      if ( objc_msgSend(v4, "caseInsensitiveCompare:", CFSTR("gzip")) )
      {
        if ( objc_msgSend(v4, "caseInsensitiveCompare:", CFSTR("br")) )
        {
          if ( objc_msgSend(v4, "caseInsensitiveCompare:", CFSTR("zstd")) )
          {
            if ( objc_msgSend(v4, "caseInsensitiveCompare:", CFSTR("deflate"))
              && objc_msgSend(v4, "caseInsensitiveCompare:", CFSTR("deflate-raw")) )
            {
              v31 = 0;
              goto LABEL_61;
            }
            v33 = objc_retainAutoreleasedReturnValue(-[NSMutableData zipDecompressed](self->_body, "zipDecompressed"));
          }
          else
          {
            v33 = objc_retainAutoreleasedReturnValue(-[NSMutableData zstdDecompressed](self->_body, "zstdDecompressed"));
          }
        }
        else
        {
          v33 = objc_retainAutoreleasedReturnValue(-[NSMutableData brotliDecompressed](self->_body, "brotliDecompressed"));
        }
      }
      else
      {
        v33 = objc_retainAutoreleasedReturnValue(-[NSMutableData gzipDecompressed](self->_body, "gzipDecompressed"));
      }
      v31 = v33;
      body = self->_body;
      if ( !v31 || v31 == body )
        goto LABEL_62;
      -[DLWHTTPMessage setHeaderField:value:](self, "setHeaderField:value:", CFSTR("Content-Encoding"), 0);
      -[NSMutableData setData:](self->_body, "setData:", v31);
LABEL_61:
      body = self->_body;
LABEL_62:
      v32 = objc_retain(body);
      objc_release(v31);
      objc_release(v4);
      goto LABEL_63;
    }
    -[DLWHTTPMessage setHeaderField:value:](self, "setHeaderField:value:", CFSTR("Transfer-Encoding"), 0);
    v15 = objc_retain(self->_body);
    if ( -[NSMutableData length](v15, "length") )
    {
      v16 = 0;
      while ( 1 )
      {
        v17 = (char *)-[NSMutableData mutableBytes](objc_retainAutorelease(v15), "mutableBytes") + v16;
        v18 = strstr(v17, "\r\n");
        if ( !v18 )
          break;
        v19 = v18;
        v20 = (unsigned __int8 *)(v17 + 1);
        while ( v20 < (unsigned __int8 *)v18 )
        {
          v21 = *v20++;
          if ( v21 == 59 )
          {
            *(v20 - 1) = 0;
            if ( byte_100804E10 == 1 )
            {
              v22 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              -[DLWLogger log:format:](v22, "log:format:", 3, CFSTR("script ignore chunk extensions"));
              objc_release(v22);
            }
            break;
          }
        }
        *v19 = 0;
        __endptr = 0;
        v23 = strtol(v17, &__endptr, 16);
        if ( !__endptr
          || *__endptr
          || (v24 = v23, v23 < 0)
          || (v25 = -[NSMutableData length](v15, "length"), v26 = v19 - v17, v25 < v19 - v17 + v24 + v16 + 4) )
        {
          if ( (byte_100804E10 & 1) == 0 )
            goto LABEL_44;
          v28 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v29 = v28;
          v30 = CFSTR("script invalid chunk length reading request body");
          goto LABEL_43;
        }
        if ( v24 )
        {
          v27 = v26 + 2;
          -[NSMutableData replaceBytesInRange:withBytes:length:](
            v15,
            "replaceBytesInRange:withBytes:length:",
            v26 + 2 + v16 + v24,
            2,
            0,
            0);
          -[NSMutableData replaceBytesInRange:withBytes:length:](
            v15,
            "replaceBytesInRange:withBytes:length:",
            v16,
            v27,
            0,
            0);
          v16 += v24;
        }
        else
        {
          -[NSMutableData setLength:](v15, "setLength:", v16);
        }
        if ( v16 >= -[NSMutableData length](v15, "length") )
          goto LABEL_44;
      }
      if ( byte_100804E10 != 1 )
        goto LABEL_44;
      v28 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v29 = v28;
      v30 = CFSTR("script missing terminating CRLF sequence for chunk reading request body");
LABEL_43:
      -[DLWLogger log:format:](v28, "log:format:", 3, v30);
      objc_release(v29);
    }
LABEL_44:
    v7 = self->_body;
    self->_body = v15;
    goto LABEL_45;
  }
LABEL_46:
  if ( v4 )
    goto LABEL_47;
  v32 = objc_retain(self->_body);
LABEL_63:
  objc_release(v3);
  return objc_autoreleaseReturnValue(v32);
}
