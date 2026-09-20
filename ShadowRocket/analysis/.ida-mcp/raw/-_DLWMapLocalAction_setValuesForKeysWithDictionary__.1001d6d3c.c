// -[DLWMapLocalAction setValuesForKeysWithDictionary:] @ 0x1001d6d3c
void __cdecl -[DLWMapLocalAction setValuesForKeysWithDictionary:](DLWMapLocalAction *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x0
  void *v6; // x22
  int v7; // w0
  int v8; // w9
  void *v9; // x21
  __CFString *v10; // x0
  __CFString *v11; // x24
  __CFString *v12; // x23
  DLWMapLocalFile *v13; // x0
  DLWMapLocalFile *file; // x8
  NSData *v15; // x22
  NSString *v16; // x0
  NSString *mimeType; // x8
  NSData *v18; // x0
  NSData *v19; // x0
  NSData *data; // x8
  int v21; // w9
  void *v22; // x22
  void *v23; // x24
  __int64 v24; // x1
  void *v25; // x23
  id v26; // x24
  void *v27; // x0
  void *v28; // x26
  __int64 v29; // x20
  __int64 v30; // x22
  void *v31; // x27
  char *v32; // x0
  char *v33; // x28
  void *v34; // x21
  void *v35; // x19
  void *v36; // x21
  void *v37; // x27
  NSDictionary *v38; // x0
  NSDictionary *headers; // x8
  void *v40; // [xsp+0h] [xbp-140h]
  void *v41; // [xsp+8h] [xbp-138h]
  DLWMapLocalAction *v42; // [xsp+10h] [xbp-130h]
  id v43; // [xsp+18h] [xbp-128h]
  __int128 v44; // [xsp+20h] [xbp-120h] BYREF
  __int128 v45; // [xsp+30h] [xbp-110h]
  __int128 v46; // [xsp+40h] [xbp-100h]
  __int128 v47; // [xsp+50h] [xbp-F0h]
  _BYTE v48[128]; // [xsp+60h] [xbp-E0h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("status-code")));
  v6 = v5;
  if ( v5 )
  {
    v7 = (unsigned int)objc_msgSend(v5, "intValue");
    if ( v7 >= 100 )
      v8 = v7;
    else
      v8 = 200;
    self->_statusCode = v8;
  }
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("data-type")));
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("data")));
  v11 = v10;
  if ( !v10 )
    v10 = &stru_100735290;
  v12 = objc_retain(v10);
  objc_release(v6);
  objc_release(v11);
  if ( (unsigned int)objc_msgSend(v9, "isEqualToString:", CFSTR("file")) )
  {
    self->_dataType = 0;
    if ( !-[__CFString length](v12, "length") )
      goto LABEL_20;
    v13 = -[DLWMapLocalFile initWithName:](objc_alloc(&OBJC_CLASS___DLWMapLocalFile), "initWithName:", v12);
    file = self->_file;
    self->_file = v13;
    objc_release(file);
    v15 = objc_retainAutoreleasedReturnValue(-[__CFString pathExtension](v12, "pathExtension"));
    v16 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWMapLocalAction mimeTypeForFileExtension:](self, "mimeTypeForFileExtension:", v15));
    mimeType = self->_mimeType;
    self->_mimeType = v16;
    objc_release(mimeType);
    v18 = v15;
    goto LABEL_14;
  }
  if ( (unsigned int)objc_msgSend(v9, "isEqualToString:", CFSTR("base64")) )
  {
    self->_dataType = 2;
    v19 = (NSData *)objc_msgSend(
                      objc_alloc((Class)&OBJC_CLASS___NSData),
                      "initWithBase64EncodedString:options:",
                      v12,
                      0);
LABEL_13:
    data = self->_data;
    self->_data = v19;
    v18 = data;
LABEL_14:
    objc_release(v18);
    goto LABEL_20;
  }
  if ( (unsigned int)objc_msgSend(v9, "isEqualToString:", CFSTR("tiny-gif")) )
  {
    v21 = 1;
  }
  else
  {
    if ( !(unsigned int)objc_msgSend(v9, "isEqualToString:", CFSTR("video")) )
    {
      self->_dataType = 3;
      v19 = objc_retainAutoreleasedReturnValue(-[__CFString dataUsingEncoding:](v12, "dataUsingEncoding:", 4));
      goto LABEL_13;
    }
    v21 = 4;
  }
  self->_dataType = v21;
LABEL_20:
  v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("header")));
  objc_release(v12);
  if ( v22 )
  {
    v41 = v9;
    v42 = self;
    v43 = v4;
    v40 = v22;
    v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v22, "componentsSeparatedByString:", CFSTR("|")));
    v25 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v24);
    v44 = 0u;
    v45 = 0u;
    v46 = 0u;
    v47 = 0u;
    v26 = objc_retain(v23);
    v27 = objc_msgSend(v26, "countByEnumeratingWithState:objects:count:", &v44, v48, 16);
    if ( v27 )
    {
      v28 = v27;
      v29 = *(_QWORD *)v45;
LABEL_23:
      v30 = 0;
      while ( 1 )
      {
        if ( *(_QWORD *)v45 != v29 )
          objc_enumerationMutation(v26);
        v31 = *(void **)(*((_QWORD *)&v44 + 1) + 8 * v30);
        v32 = (char *)objc_msgSend(v31, "rangeOfString:", CFSTR(":"));
        if ( v32 == (char *)0x7FFFFFFFFFFFFFFFLL )
          break;
        v33 = v32;
        v34 = objc_retainAutoreleasedReturnValue(objc_msgSend(v31, "substringToIndex:", v32));
        v35 = objc_retainAutoreleasedReturnValue(objc_msgSend(v34, "dlw_trim"));
        objc_release(v34);
        v36 = objc_retainAutoreleasedReturnValue(objc_msgSend(v31, "substringFromIndex:", v33 + 1));
        v37 = objc_retainAutoreleasedReturnValue(objc_msgSend(v36, "dlw_trim"));
        objc_release(v36);
        objc_msgSend(v25, "setObject:forKeyedSubscript:", v37, v35);
        objc_release(v37);
        objc_release(v35);
        if ( v28 == (void *)++v30 )
        {
          v28 = objc_msgSend(v26, "countByEnumeratingWithState:objects:count:", &v44, v48, 16);
          if ( v28 )
            goto LABEL_23;
          break;
        }
      }
    }
    objc_release(v26);
    v38 = (NSDictionary *)objc_msgSend(v25, "copy");
    headers = v42->_headers;
    v42->_headers = v38;
    objc_release(headers);
    objc_release(v25);
    objc_release(v26);
    v4 = v43;
    v22 = v40;
    v9 = v41;
  }
  objc_release(v9);
  objc_release(v22);
  objc_release(v4);
}
