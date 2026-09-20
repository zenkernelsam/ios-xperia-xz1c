// -[DLWHTTPParser splitUrlHost:port:] @ 0x100019d34
unsigned int __cdecl -[DLWHTTPParser splitUrlHost:port:](DLWHTTPParser *self, SEL a2, id *a3, unsigned __int16 *a4)
{
  DLWScriptStream *v6; // x22
  NSString *v7; // x23
  NSUInteger v8; // x24
  unsigned __int64 v9; // x19
  __int64 v10; // x28
  char *v11; // x22
  unsigned __int64 v12; // x23
  char *v13; // x24
  DLWScriptStream *v14; // x26
  NSString *v15; // x27
  int v16; // w25
  DLWScriptStream *v17; // x25
  NSString *v18; // x26
  char *v19; // x27
  DLWScriptStream *v20; // x26
  NSString *v21; // x27
  NSUInteger v22; // x28
  DLWScriptStream *v23; // x26
  NSString *v24; // x27
  DLWScriptStream *v25; // x28
  NSString *v26; // x19
  NSComparisonResult v27; // x25
  DLWScriptStream *v28; // x19
  NSString *v29; // x25
  char *v30; // x26
  DLWScriptStream *v31; // x19
  NSString *v32; // x21
  DLWScriptStream *v33; // x25
  NSString *v34; // x26
  NSComparisonResult v35; // x27
  DLWScriptStream *v36; // x19
  NSString *v37; // x23
  const char *v38; // x22
  size_t v39; // x0
  unsigned int result; // w0
  id v41; // x0
  void *v42; // x22
  DLWScriptStream *v43; // x23
  NSString *v44; // x24
  DLWScriptStream *v45; // x25
  NSString *v46; // x26
  unsigned int v47; // w19
  DLWLogger *v48; // x23
  DLWScriptStream *v49; // x24
  const __CFString *v50; // x28
  DLWScriptStream *v51; // x19
  NSNumber *v52; // x25
  DLWScriptStream *v53; // x26
  NSString *v54; // x27
  __int64 v55; // x19
  __int64 v56; // x27
  NSString *v57; // x19
  DLWScriptStream *v58; // x20
  id v59; // x0
  unsigned __int16 v60; // w8
  DLWScriptStream *v61; // x25
  NSString *v62; // x26
  DLWScriptStream *v63; // x25
  NSString *v64; // x26
  DLWScriptStream *v65; // x26
  NSString *v66; // x0
  NSString *v67; // x27
  NSString *v68; // x24
  DLWScriptStream *v69; // x26
  NSString *v70; // x27
  DLWScriptStream *v71; // x0
  NSString *v72; // x23
  NSString *v73; // x0
  DLWScriptStream *v74; // x19
  NSString *v75; // x21
  DLWScriptStream *v76; // x19
  NSString *v77; // x21
  void *v78; // x24
  DLWScriptStream *v79; // x19
  _OWORD v81[2]; // [xsp+30h] [xbp-70h] BYREF

  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](v6, "url"));
  v8 = -[NSString length](v7, "length");
  objc_release(v7);
  objc_release(v6);
  if ( !v8 )
    goto LABEL_32;
  v9 = 0;
  v10 = 0;
  v11 = 0;
  v12 = 0;
  v13 = 0;
  do
  {
    v14 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
    v15 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](v14, "url"));
    v16 = -[NSString characterAtIndex:](v15, "characterAtIndex:", v13);
    objc_release(v15);
    objc_release(v14);
    if ( v16 <= 57 )
    {
      if ( v16 == 46 )
      {
        if ( !v12 )
          break;
        goto LABEL_21;
      }
      if ( v16 == 47 )
      {
        if ( v10 != 1 )
        {
          if ( v10 == 2 )
            goto LABEL_23;
          ++v10;
          goto LABEL_21;
        }
        v11 = v13 + 1;
        goto LABEL_20;
      }
      goto LABEL_15;
    }
    if ( v16 == 58 )
    {
      ++v9;
      v12 = (unsigned __int64)v13;
      goto LABEL_21;
    }
    if ( v16 == 91 || v16 == 93 )
      break;
LABEL_15:
    if ( v10 == 2 )
    {
      if ( (unsigned int)(v16 - 48) >= 0xA && (unsigned int)(v16 - 97) > 5 )
        break;
LABEL_20:
      v10 = 2;
    }
LABEL_21:
    ++v13;
    v17 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
    v18 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](v17, "url"));
    v19 = -[NSString length](v18, "length");
    objc_release(v18);
    objc_release(v17);
  }
  while ( v13 < v19 );
  v13 = 0;
LABEL_23:
  if ( v9 < 3 )
  {
LABEL_32:
    memset(v81, 0, sizeof(v81));
    v36 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
    v37 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](v36, "url"));
    v38 = -[NSString UTF8String](objc_retainAutorelease(v37), "UTF8String");
    objc_release(v37);
    objc_release(v36);
    v39 = strlen(v38);
    urlparse_parse_url(v38, v39, 0, v81);
    result = 0;
    if ( (v81[0] & 2) == 0 || !WORD5(v81[0]) )
      return result;
    v41 = objc_alloc((Class)&OBJC_CLASS___NSString);
    v42 = objc_msgSend(v41, "initWithBytes:length:encoding:", &v38[WORD4(v81[0])], WORD5(v81[0]), 4);
    v43 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
    v44 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](v43, "host"));
    if ( -[NSString length](v44, "length") )
    {
      v45 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
      v46 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](v45, "host"));
      if ( ((unsigned int)objc_msgSend(v42, "isEqualToString:", v46) & 1) == 0 )
      {
        v47 = (unsigned int)objc_msgSend(v42, "isValidIpAddress");
        objc_release(v46);
        objc_release(v45);
        objc_release(v44);
        objc_release(v43);
        if ( !v47 )
        {
LABEL_48:
          v59 = objc_retainAutorelease(v42);
          *a3 = v42;
          v60 = WORD1(v81[0]);
          if ( !WORD1(v81[0]) )
            v60 = 80;
          *a4 = v60;
          objc_release(v59);
          return 32;
        }
        if ( byte_100804E10 == 1 )
        {
          v48 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v49 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
          if ( -[DLWScriptStream isTcpStream](v49, "isTcpStream") )
            v50 = CFSTR("tcp");
          else
            v50 = CFSTR("proxy");
          v51 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
          v52 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](v51, "uuid"));
          v53 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
          v54 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](v53, "host"));
          -[DLWLogger log:format:](
            v48,
            "log:format:",
            3,
            CFSTR("%@ stream <%@> replace http url host %@ => %@"),
            v50,
            v52,
            v42,
            v54);
          objc_release(v54);
          objc_release(v53);
          objc_release(v52);
          objc_release(v51);
          objc_release(v49);
          objc_release(v48);
        }
        v55 = WORD4(v81[0]);
        if ( WORD1(v81[0]) == 80 )
          v56 = WORD5(v81[0]) + 3LL;
        else
          v56 = WORD5(v81[0]);
        v43 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
        v44 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](v43, "url"));
        v45 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
        v46 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](v45, "host"));
        v57 = objc_retainAutoreleasedReturnValue(
                -[NSString stringByReplacingCharactersInRange:withString:](
                  v44,
                  "stringByReplacingCharactersInRange:withString:",
                  v55,
                  v56,
                  v46));
        v58 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
        -[DLWScriptStream setUrl:](v58, "setUrl:", v57);
        objc_release(v58);
        objc_release(v57);
      }
      objc_release(v46);
      objc_release(v45);
    }
    objc_release(v44);
    objc_release(v43);
    goto LABEL_48;
  }
  if ( v13 )
  {
    if ( v12 )
      goto LABEL_26;
LABEL_53:
    v63 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
    v64 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](v63, "url"));
    v12 = -[NSString length](v64, "length");
    objc_release(v64);
    objc_release(v63);
  }
  else
  {
    v61 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
    v62 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](v61, "url"));
    v13 = -[NSString length](v62, "length");
    objc_release(v62);
    objc_release(v61);
    if ( !v12 )
      goto LABEL_53;
  }
LABEL_26:
  if ( v12 <= (unsigned __int64)v11 )
    return 0;
  v20 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
  v21 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](v20, "host"));
  v22 = -[NSString length](v21, "length");
  objc_release(v21);
  objc_release(v20);
  if ( v22 )
  {
    v23 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
    v24 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](v23, "url"));
    v25 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
    v26 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](v25, "host"));
    v27 = -[NSString compare:options:range:](v24, "compare:options:range:", v26, 0, v11, v13 - v11);
    objc_release(v26);
    objc_release(v25);
    objc_release(v24);
    objc_release(v23);
    if ( v27 == NSOrderedSame )
      goto LABEL_31;
    v28 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
    v29 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](v28, "host"));
    v30 = -[NSString length](v29, "length");
    objc_release(v29);
    objc_release(v28);
    if ( (unsigned __int64)v30 >= v13 - v11 )
      goto LABEL_31;
    v31 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
    v32 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](v31, "url"));
    v33 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
    v34 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](v33, "host"));
    v35 = -[NSString compare:options:range:](v32, "compare:options:range:", v34, 0, v11, v12 - (_QWORD)v11);
    objc_release(v34);
    objc_release(v33);
    objc_release(v32);
    objc_release(v31);
    if ( v35 )
    {
LABEL_31:
      *a4 = 80;
      goto LABEL_57;
    }
    v74 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
    v75 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](v74, "url"));
    v68 = objc_retainAutoreleasedReturnValue(-[NSString substringWithRange:](v75, "substringWithRange:", v12 + 1, &v13[~v12]));
    objc_release(v75);
    v71 = v74;
LABEL_59:
    objc_release(v71);
    *a4 = (unsigned __int16)-[NSString intValue](v68, "intValue");
    objc_release(v68);
  }
  else
  {
    v65 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
    v66 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](v65, "url"));
    v67 = v66;
    if ( v9 >= 8 )
    {
      v68 = objc_retainAutoreleasedReturnValue(-[NSString substringWithRange:](v66, "substringWithRange:", v12 + 1, &v13[~v12]));
      objc_release(v67);
      objc_release(v65);
      v69 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
      v70 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](v69, "url"));
      *a3 = objc_autorelease(objc_retainAutoreleasedReturnValue(-[NSString substringWithRange:](v70, "substringWithRange:", v11, v12 - (_QWORD)v11)));
      objc_release(v70);
      v71 = v69;
      goto LABEL_59;
    }
    v72 = objc_retainAutoreleasedReturnValue(-[NSString substringWithRange:](v66, "substringWithRange:", v11, v13 - v11));
    objc_release(v67);
    objc_release(v65);
    v73 = objc_retainAutorelease(v72);
    *a3 = v72;
    *a4 = 80;
    objc_release(v73);
LABEL_57:
    v12 = (unsigned __int64)v13;
  }
  v76 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
  v77 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](v76, "url"));
  v78 = -[NSString mutableCopy](v77, "mutableCopy");
  objc_release(v77);
  objc_release(v76);
  objc_msgSend(v78, "insertString:atIndex:", CFSTR("]"), v12);
  objc_msgSend(v78, "insertString:atIndex:", CFSTR("["), v11);
  v79 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParser stream](self, "stream"));
  -[DLWScriptStream setUrl:](v79, "setUrl:", v78);
  objc_release(v79);
  objc_release(v78);
  return 16;
}
