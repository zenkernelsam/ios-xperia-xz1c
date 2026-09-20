// -[DLWHTTPRewriteRule executeHeaderAction:message:isRequest:uuid:] @ 0x1001d7e74
void __cdecl -[DLWHTTPRewriteRule executeHeaderAction:message:isRequest:uuid:](
        DLWHTTPRewriteRule *self,
        SEL a2,
        id a3,
        id a4,
        bool a5,
        id a6)
{
  _BOOL4 v7; // w23
  id v10; // x24
  id v11; // x19
  id v12; // x21
  id v13; // x20
  __int64 v14; // x0
  void *v15; // x24
  void *v16; // x0
  void *v17; // x25
  __int64 v18; // x26
  void *i; // x27
  DLWLogger *v20; // x24
  const char *v21; // x26
  NSRegularExpression *v22; // x22
  NSString *v23; // x23
  void *v24; // x25
  void *v25; // x25
  unsigned __int64 v26; // x24
  void *v27; // x25
  void *v28; // x24
  DLWLogger *v29; // x0
  const char *v30; // x8
  void *v31; // x26
  void *v32; // x27
  void *v33; // x28
  void *v34; // x24
  void *v35; // x25
  const char *v36; // x27
  void *v37; // x0
  void *v38; // x25
  void *v39; // x25
  void *v40; // x26
  DLWLogger *v41; // x25
  const char *v42; // x28
  NSRegularExpression *v43; // x22
  NSString *v44; // x23
  void *v45; // x26
  void *v46; // x27
  unsigned __int64 v47; // [xsp+30h] [xbp-140h]
  const char *v48; // [xsp+40h] [xbp-130h]
  DLWLogger *v49; // [xsp+48h] [xbp-128h]
  __int128 v50; // [xsp+50h] [xbp-120h] BYREF
  __int128 v51; // [xsp+60h] [xbp-110h]
  __int128 v52; // [xsp+70h] [xbp-100h]
  __int128 v53; // [xsp+80h] [xbp-F0h]
  _BYTE v54[128]; // [xsp+90h] [xbp-E0h] BYREF

  v7 = a5;
  v10 = objc_retain(a3);
  v11 = objc_retain(a4);
  v12 = objc_retain(a6);
  v13 = objc_retain(v10);
  v14 = (__int64)objc_msgSend(v13, "behavior");
  if ( v14 > 2 )
  {
    if ( v14 == 3 )
    {
      v38 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "name"));
      v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "valueForHeaderField:", v38));
      objc_release(v38);
      if ( v20 )
      {
        v39 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "name"));
        v40 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "value"));
        objc_msgSend(v11, "setHeaderField:value:", v39, v40);
        objc_release(v40);
        objc_release(v39);
      }
      if ( byte_100804E10 != 1 )
        goto LABEL_39;
      v41 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      if ( v7 )
        v42 = "request";
      else
        v42 = "response";
      v43 = objc_retainAutoreleasedReturnValue(-[DLWHTTPRewriteRule regex](self, "regex"));
      v44 = objc_retainAutoreleasedReturnValue(-[NSRegularExpression pattern](v43, "pattern"));
      v45 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "name"));
      v46 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "value"));
      -[DLWLogger log:format:](
        v41,
        "log:format:",
        3,
        CFSTR("stream <%@> http-%s %@ header-replace => %@ value => %@ success => %d"),
        v12,
        v42,
        v44,
        v45,
        v46,
        v20 != 0);
      objc_release(v46);
      objc_release(v45);
      objc_release(v44);
      objc_release(v43);
      v37 = v41;
LABEL_38:
      objc_release(v37);
LABEL_39:
      objc_release(v20);
      goto LABEL_40;
    }
    if ( v14 != 4 )
      goto LABEL_40;
    v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "name"));
    v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "valueForHeaderField:", v25));
    objc_release(v25);
    if ( v26 )
    {
      v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "executeWithString:", v26));
      objc_release((id)v26);
      v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "name"));
      objc_msgSend(v11, "setHeaderField:value:", v28, v27);
      objc_release(v28);
      objc_release(v27);
      v26 = v27 != 0;
    }
    if ( byte_100804E10 != 1 )
      goto LABEL_40;
    v29 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v30 = "response";
    if ( v7 )
      v30 = "request";
    v48 = v30;
    v49 = v29;
    v22 = objc_retainAutoreleasedReturnValue(-[DLWHTTPRewriteRule regex](self, "regex"));
    v23 = objc_retainAutoreleasedReturnValue(-[NSRegularExpression pattern](v22, "pattern"));
    v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "name"));
    v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "regex"));
    v32 = objc_retainAutoreleasedReturnValue(objc_msgSend(v31, "pattern"));
    v33 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "value"));
    v47 = v26;
    v20 = v49;
    -[DLWLogger log:format:](
      v49,
      "log:format:",
      3,
      CFSTR("stream <%@> http-%s %@ header-replace-regex => %@ pattern => %@ value => %@ success => %d"),
      v12,
      v48,
      v23,
      v24,
      v32,
      v33,
      v47);
    objc_release(v33);
    objc_release(v32);
LABEL_29:
    objc_release(v31);
LABEL_30:
    objc_release(v24);
    objc_release(v23);
    v37 = v22;
    goto LABEL_38;
  }
  if ( v14 == 1 )
  {
    v34 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "name"));
    v35 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "value"));
    objc_msgSend(v11, "setHeaderField:value:", v34, v35);
    objc_release(v35);
    objc_release(v34);
    if ( byte_100804E10 != 1 )
      goto LABEL_40;
    v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    if ( v7 )
      v36 = "request";
    else
      v36 = "response";
    v22 = objc_retainAutoreleasedReturnValue(-[DLWHTTPRewriteRule regex](self, "regex"));
    v23 = objc_retainAutoreleasedReturnValue(-[NSRegularExpression pattern](v22, "pattern"));
    v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "name"));
    v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "value"));
    -[DLWLogger log:format:](
      v20,
      "log:format:",
      3,
      CFSTR("stream <%@> http-%s %@ header-add => %@ value => %@"),
      v12,
      v36,
      v23,
      v24,
      v31);
    goto LABEL_29;
  }
  if ( v14 == 2 )
  {
    v52 = 0u;
    v53 = 0u;
    v50 = 0u;
    v51 = 0u;
    v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "names"));
    v16 = objc_msgSend(v15, "countByEnumeratingWithState:objects:count:", &v50, v54, 16);
    if ( v16 )
    {
      v17 = v16;
      v18 = *(_QWORD *)v51;
      do
      {
        for ( i = 0; i != v17; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v51 != v18 )
            objc_enumerationMutation(v15);
          objc_msgSend(v11, "setHeaderField:value:", *(_QWORD *)(*((_QWORD *)&v50 + 1) + 8LL * (_QWORD)i), 0);
        }
        v17 = objc_msgSend(v15, "countByEnumeratingWithState:objects:count:", &v50, v54, 16);
      }
      while ( v17 );
    }
    objc_release(v15);
    if ( byte_100804E10 == 1 )
    {
      v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      if ( v7 )
        v21 = "request";
      else
        v21 = "response";
      v22 = objc_retainAutoreleasedReturnValue(-[DLWHTTPRewriteRule regex](self, "regex"));
      v23 = objc_retainAutoreleasedReturnValue(-[NSRegularExpression pattern](v22, "pattern"));
      v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "name"));
      -[DLWLogger log:format:](
        v20,
        "log:format:",
        3,
        CFSTR("stream <%@> http-%s %@ header-del => %@"),
        v12,
        v21,
        v23,
        v24);
      goto LABEL_30;
    }
  }
LABEL_40:
  objc_release(v13);
  objc_release(v12);
  objc_release(v11);
  objc_release(v13);
}
