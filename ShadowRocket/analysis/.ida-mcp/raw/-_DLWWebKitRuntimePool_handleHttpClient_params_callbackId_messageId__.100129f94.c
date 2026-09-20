// -[DLWWebKitRuntimePool handleHttpClient:params:callbackId:messageId:] @ 0x100129f94
void __cdecl -[DLWWebKitRuntimePool handleHttpClient:params:callbackId:messageId:](
        DLWWebKitRuntimePool *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6)
{
  NSArray *v9; // x20
  __int64 v10; // x0
  NSArray *v11; // x23
  __int64 v12; // x0
  NSURL *v13; // x19
  NSMutableURLRequest *v14; // x25
  __int64 v15; // x0
  void *v16; // x0
  NSNumber *v17; // x19
  NSNumber *v18; // x24
  NSDictionary *v19; // x25
  NSNull *v20; // x21
  NSNumber *v21; // x26
  void *v22; // x26
  __int64 v23; // x0
  NSData *v24; // x19
  __int64 v25; // x0
  __int64 v26; // x0
  void *v27; // x24
  __int64 v28; // x0
  __int64 v29; // x27
  void *v30; // x19
  __int64 v31; // x0
  void *v32; // x8
  void *v33; // x0
  __int64 v34; // x0
  __int64 *v35; // x21
  id v36; // x8
  DLWScriptContext *v37; // x28
  id v38; // x21
  DLWScriptContext *v39; // x21
  __int64 v40; // x0
  void *v41; // x21
  __int64 v42; // x0
  id v43; // [xsp+0h] [xbp-1C0h]
  id v44; // [xsp+0h] [xbp-1C0h]
  unsigned int v45; // [xsp+Ch] [xbp-1B4h]
  id v46; // [xsp+10h] [xbp-1B0h]
  id v47; // [xsp+18h] [xbp-1A8h]
  id v49; // [xsp+28h] [xbp-198h]
  id v50; // [xsp+30h] [xbp-190h]
  id v51; // [xsp+38h] [xbp-188h]
  _QWORD v52[4]; // [xsp+40h] [xbp-180h] BYREF
  id v53; // [xsp+60h] [xbp-160h]
  id v54; // [xsp+68h] [xbp-158h]
  id v55; // [xsp+70h] [xbp-150h] BYREF
  char v56; // [xsp+78h] [xbp-148h]
  id location; // [xsp+80h] [xbp-140h] BYREF
  _QWORD v58[4]; // [xsp+88h] [xbp-138h] BYREF
  id v59; // [xsp+A8h] [xbp-118h]
  __int64 *v60; // [xsp+B0h] [xbp-110h]
  __int64 *v61; // [xsp+B8h] [xbp-108h]
  __int64 v62; // [xsp+C0h] [xbp-100h] BYREF
  __int64 *v63; // [xsp+C8h] [xbp-F8h]
  __int64 v64; // [xsp+D0h] [xbp-F0h]
  __int64 (__fastcall *v65)(); // [xsp+D8h] [xbp-E8h]
  __int64 (__fastcall *v66)(); // [xsp+E0h] [xbp-E0h]
  id v67; // [xsp+E8h] [xbp-D8h]
  __int64 v68; // [xsp+F0h] [xbp-D0h] BYREF
  __int64 *v69; // [xsp+F8h] [xbp-C8h]
  __int64 v70; // [xsp+100h] [xbp-C0h]
  char v71; // [xsp+108h] [xbp-B8h]
  _QWORD v72[3]; // [xsp+110h] [xbp-B0h] BYREF
  _QWORD v73[3]; // [xsp+128h] [xbp-98h] BYREF
  _QWORD v74[4]; // [xsp+140h] [xbp-80h] BYREF

  v49 = objc_retain(a3);
  v9 = (NSArray *)objc_retain(a4);
  v50 = objc_retain(a5);
  v51 = objc_retain(a6);
  v10 = objc_opt_class(&OBJC_CLASS___NSString);
  if ( (objc_opt_isKindOfClass(v9, v10) & 1) == 0 )
  {
    v12 = objc_opt_class(&OBJC_CLASS___NSDictionary);
    if ( (objc_opt_isKindOfClass(v9, v12) & 1) == 0 )
      goto LABEL_16;
    v11 = objc_retainAutoreleasedReturnValue(-[NSArray objectForKeyedSubscript:](v9, "objectForKeyedSubscript:", CFSTR("url")));
    if ( !v11 )
      goto LABEL_16;
LABEL_6:
    v13 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:](&OBJC_CLASS___NSURL, "URLWithString:", v11));
    v14 = objc_retainAutoreleasedReturnValue(+[NSMutableURLRequest requestWithURL:](&OBJC_CLASS___NSMutableURLRequest, "requestWithURL:", v13));
    objc_release(v13);
    -[NSMutableURLRequest setHTTPMethod:](v14, "setHTTPMethod:", v49);
    -[NSMutableURLRequest setTimeoutInterval:](v14, "setTimeoutInterval:", 5.0);
    v68 = 0;
    v69 = &v68;
    v70 = 0x2020000000LL;
    v71 = 1;
    v62 = 0;
    v63 = &v62;
    v64 = 0x3032000000LL;
    v65 = sub_10012A870;
    v66 = sub_10012A880;
    v67 = &stru_100735290;
    v46 = objc_retainAutoreleasedReturnValue(-[NSArray objectForKeyedSubscript:](v9, "objectForKeyedSubscript:", CFSTR("headers")));
    v15 = objc_opt_class(&OBJC_CLASS___NSDictionary);
    if ( (objc_opt_isKindOfClass(v46, v15) & 1) != 0 )
    {
      v58[0] = _NSConcreteStackBlock;
      v58[1] = 3254779904LL;
      v58[2] = sub_10012A888;
      v58[3] = &unk_100718BE0;
      v60 = &v68;
      v61 = &v62;
      v59 = objc_retain(v14);
      objc_msgSend(v46, "enumerateKeysAndObjectsUsingBlock:", v58);
      objc_release(v59);
    }
    if ( *((_BYTE *)v69 + 24) == 1 )
      -[NSMutableURLRequest setValue:forHTTPHeaderField:](
        v14,
        "setValue:forHTTPHeaderField:",
        CFSTR("true"),
        CFSTR("X-Surge-Skip-Scripting"));
    if ( objc_msgSend((id)v63[5], "length") )
      -[NSMutableURLRequest setValue:forHTTPHeaderField:](
        v14,
        "setValue:forHTTPHeaderField:",
        v63[5],
        CFSTR("X-Surge-Policy"));
    v47 = objc_retainAutoreleasedReturnValue(-[NSArray objectForKeyedSubscript:](v9, "objectForKeyedSubscript:", CFSTR("timeout")));
    if ( v47 )
      -[NSMutableURLRequest setTimeoutInterval:](v14, "setTimeoutInterval:", (double)(int)objc_msgSend(v47, "intValue"));
    v16 = objc_retainAutoreleasedReturnValue(-[NSArray objectForKeyedSubscript:](v9, "objectForKeyedSubscript:", CFSTR("binary-mode")));
    v43 = v16;
    if ( v16 )
      v45 = (unsigned int)objc_msgSend(v16, "boolValue", v16);
    else
      v45 = 0;
    v22 = objc_retainAutoreleasedReturnValue(-[NSArray objectForKeyedSubscript:](v9, "objectForKeyedSubscript:", CFSTR("body"), v43));
    if ( !v22 )
    {
LABEL_28:
      v27 = objc_retainAutoreleasedReturnValue(-[NSArray objectForKeyedSubscript:](v9, "objectForKeyedSubscript:", CFSTR("proxy")));
      if ( v27 && (v28 = objc_opt_class(&OBJC_CLASS___NSNumber), (objc_opt_isKindOfClass(v27, v28) & 1) != 0) )
        v29 = (__int64)objc_msgSend(v27, "boolValue");
      else
        v29 = 1;
      v30 = objc_retainAutoreleasedReturnValue(-[NSArray objectForKeyedSubscript:](v9, "objectForKeyedSubscript:", CFSTR("policy")));
      if ( !v30 )
        goto LABEL_38;
      v31 = objc_opt_class(&OBJC_CLASS___NSNumber);
      if ( (objc_opt_isKindOfClass(v30, v31) & 1) != 0 )
      {
        v32 = objc_retainAutoreleasedReturnValue(objc_msgSend(v30, "stringValue"));
        v33 = (void *)v63[5];
        v63[5] = (__int64)v32;
      }
      else
      {
        v34 = objc_opt_class(&OBJC_CLASS___NSString);
        if ( (objc_opt_isKindOfClass(v30, v34) & 1) == 0 )
        {
LABEL_38:
          v37 = objc_retainAutoreleasedReturnValue(+[DLWScriptContext sharedInstance](&OBJC_CLASS___DLWScriptContext, "sharedInstance"));
          v38 = objc_retainAutoreleasedReturnValue(
                  -[DLWScriptContext signWithPolicy:skipScripting:](
                    v37,
                    "signWithPolicy:skipScripting:",
                    v63[5],
                    *((unsigned __int8 *)v69 + 24)));
          objc_release(v37);
          -[NSMutableURLRequest setValue:forHTTPHeaderField:](
            v14,
            "setValue:forHTTPHeaderField:",
            v38,
            CFSTR("Proxy-Authorization"));
          objc_release(v38);
          objc_initWeak(&location, self);
          v39 = objc_retainAutoreleasedReturnValue(+[DLWScriptContext sharedInstance](&OBJC_CLASS___DLWScriptContext, "sharedInstance"));
          v52[0] = _NSConcreteStackBlock;
          v52[1] = 3254779904LL;
          v52[2] = sub_10012A9EC;
          v52[3] = &unk_10071BD40;
          objc_copyWeak(&v55, &location);
          v56 = v45;
          v53 = objc_retain(v50);
          v54 = objc_retain(v51);
          -[DLWScriptContext request:proxy:completionHandler:](v39, "request:proxy:completionHandler:", v14, v29, v52);
          objc_release(v39);
          objc_release(v54);
          objc_release(v53);
          objc_destroyWeak(&v55);
          objc_destroyWeak(&location);
          objc_release(v30);
          objc_release(v27);
          objc_release(v22);
          objc_release(v44);
          objc_release(v47);
          objc_release(v46);
          _Block_object_dispose(&v62, 8);
          objc_release(v67);
          _Block_object_dispose(&v68, 8);
          objc_release(v14);
          goto LABEL_39;
        }
        v35 = v63;
        v36 = objc_retain(v30);
        v33 = (void *)v35[5];
        v35[5] = (__int64)v36;
      }
      objc_release(v33);
      goto LABEL_38;
    }
    v23 = objc_opt_class(&OBJC_CLASS___NSString);
    if ( (objc_opt_isKindOfClass(v22, v23) & 1) != 0 )
    {
      if ( v45 )
        v24 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBase64String:](&OBJC_CLASS___NSData, "dataWithBase64String:", v22));
      else
        v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v22, "dataUsingEncoding:", 4));
      -[NSMutableURLRequest setHTTPBody:](v14, "setHTTPBody:", v24);
      goto LABEL_27;
    }
    v25 = objc_opt_class(&OBJC_CLASS___NSArray);
    if ( (objc_opt_isKindOfClass(v22, v25) & 1) == 0 )
    {
      v26 = objc_opt_class(&OBJC_CLASS___NSDictionary);
      if ( (objc_opt_isKindOfClass(v22, v26) & 1) == 0 )
      {
        v40 = objc_opt_class(&OBJC_CLASS___NSNumber);
        if ( (objc_opt_isKindOfClass(v22, v40) & 1) != 0 )
        {
          v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v22, "stringValue"));
          v41 = objc_retainAutoreleasedReturnValue(-[NSData dataUsingEncoding:](v24, "dataUsingEncoding:", 4));
          -[NSMutableURLRequest setHTTPBody:](v14, "setHTTPBody:", v41);
          objc_release(v41);
LABEL_27:
          objc_release(v24);
          goto LABEL_28;
        }
        v42 = objc_opt_class(&OBJC_CLASS___NSDate);
        if ( (objc_opt_isKindOfClass(v22, v42) & 1) == 0 )
          goto LABEL_28;
      }
    }
    v24 = objc_retainAutoreleasedReturnValue(
            +[NSJSONSerialization dataWithJSONObject:options:error:](
              &OBJC_CLASS___NSJSONSerialization,
              "dataWithJSONObject:options:error:",
              v22,
              0,
              0));
    -[NSMutableURLRequest setHTTPBody:](v14, "setHTTPBody:", v24);
    goto LABEL_27;
  }
  v11 = v9;
  v9 = (NSArray *)objc_retain(__NSDictionary0__);
  if ( v11 )
    goto LABEL_6;
LABEL_16:
  v74[0] = CFSTR("Invalid URL");
  v72[0] = CFSTR("statusCode");
  v17 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 0));
  v73[0] = v17;
  v72[1] = CFSTR("status");
  v18 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 0));
  v73[1] = v18;
  v72[2] = CFSTR("headers");
  v73[2] = __NSDictionary0__;
  v19 = objc_retainAutoreleasedReturnValue(
          +[NSDictionary dictionaryWithObjects:forKeys:count:](
            &OBJC_CLASS___NSDictionary,
            "dictionaryWithObjects:forKeys:count:",
            v73,
            v72,
            3));
  v74[1] = v19;
  v20 = objc_retainAutoreleasedReturnValue(+[NSNull null](&OBJC_CLASS___NSNull, "null"));
  v74[2] = v20;
  v21 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 0));
  v74[3] = v21;
  v11 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v74, 4));
  objc_release(v21);
  objc_release(v20);
  objc_release(v19);
  objc_release(v18);
  objc_release(v17);
  -[DLWWebKitRuntimePool callbackToJS:messageId:arguments:](self, "callbackToJS:messageId:arguments:", v50, v51, v11);
LABEL_39:
  objc_release(v11);
  objc_release(v51);
  objc_release(v50);
  objc_release(v9);
  objc_release(v49);
}
