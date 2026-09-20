// -[DLWScriptRequest doRequestTask:] @ 0x100015ad0
void __cdecl -[DLWScriptRequest doRequestTask:](DLWScriptRequest *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x22
  void *v6; // x20
  void *v7; // x22
  NSURL *v8; // x23
  NSMutableURLRequest *v9; // x21
  __int64 v10; // x23
  DLWScriptContext *v11; // x22
  id v12; // x24
  void *v13; // x22
  DLWScriptContext *v14; // x22
  NSMutableURLRequest *v15; // x22
  void *v16; // x23
  NSURL *v17; // x24
  void *v18; // x23
  void *v19; // x24
  void *v20; // x23
  unsigned __int64 v21; // x2
  void *v22; // x23
  __CFString *v23; // x24
  NSData *v24; // x0
  NSData *v25; // x25
  void *v26; // x23
  void *v27; // x24
  int v28; // w0
  double v29; // d8
  double v30; // d0
  void *v31; // x24
  void *v32; // x25
  void *v33; // x24
  NSString *v34; // x26
  NSData *v35; // x0
  void *v36; // x24
  void *v37; // x25
  NSString *v38; // x0
  void *v39; // x8
  id v40; // x0
  void *v41; // x24
  unsigned int v42; // w25
  __CFString *v43; // x0
  _QWORD v44[4]; // [xsp+10h] [xbp-110h] BYREF
  id v45; // [xsp+30h] [xbp-F0h]
  _QWORD v46[4]; // [xsp+38h] [xbp-E8h] BYREF
  id v47; // [xsp+58h] [xbp-C8h]
  __int64 *v48; // [xsp+60h] [xbp-C0h]
  __int64 *v49; // [xsp+68h] [xbp-B8h]
  __int64 v50; // [xsp+70h] [xbp-B0h] BYREF
  __int64 *v51; // [xsp+78h] [xbp-A8h]
  __int64 v52; // [xsp+80h] [xbp-A0h]
  __int64 (__fastcall *v53)(); // [xsp+88h] [xbp-98h]
  __int64 (__fastcall *v54)(); // [xsp+90h] [xbp-90h]
  id v55; // [xsp+98h] [xbp-88h]
  __int64 v56; // [xsp+A0h] [xbp-80h] BYREF
  __int64 *v57; // [xsp+A8h] [xbp-78h]
  __int64 v58; // [xsp+B0h] [xbp-70h]
  char v59; // [xsp+B8h] [xbp-68h]

  v4 = objc_retain(a3);
  v56 = 0;
  v57 = &v56;
  v58 = 0x2020000000LL;
  v59 = 1;
  v50 = 0;
  v51 = &v50;
  v52 = 0x3032000000LL;
  v53 = sub_100016494;
  v54 = sub_1000164A4;
  v55 = &stru_100735290;
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "urlOrOptions"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "value"));
  objc_release(v5);
  if ( !(unsigned int)objc_msgSend(v6, "isString") )
  {
    if ( !(unsigned int)objc_msgSend(v6, "isObject") || !(unsigned int)objc_msgSend(v6, "hasProperty:", CFSTR("url")) )
    {
      -[DLWScriptRequest callbackRequestTask:](self, "callbackRequestTask:", v4);
      goto LABEL_16;
    }
    v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "valueForProperty:", CFSTR("url")));
    if ( ((unsigned int)-[NSMutableURLRequest isString](v15, "isString") & 1) == 0 )
    {
      -[DLWScriptRequest callbackRequestTask:](self, "callbackRequestTask:", v4);
      goto LABEL_4;
    }
    v16 = objc_retainAutoreleasedReturnValue(-[NSMutableURLRequest toString](v15, "toString"));
    v17 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:](&OBJC_CLASS___NSURL, "URLWithString:", v16));
    v9 = objc_retainAutoreleasedReturnValue(+[NSMutableURLRequest requestWithURL:](&OBJC_CLASS___NSMutableURLRequest, "requestWithURL:", v17));
    objc_release(v17);
    objc_release(v16);
    if ( (unsigned int)objc_msgSend(v6, "hasProperty:", CFSTR("headers")) )
    {
      v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "valueForProperty:", CFSTR("headers")));
      if ( (unsigned int)objc_msgSend(v18, "isObject") )
      {
        v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v18, "toDictionary"));
        v46[0] = _NSConcreteStackBlock;
        v46[1] = 3254779904LL;
        v46[2] = sub_1000164AC;
        v46[3] = &unk_100718BE0;
        v48 = &v56;
        v49 = &v50;
        v47 = objc_retain(v9);
        objc_msgSend(v19, "enumerateKeysAndObjectsUsingBlock:", v46);
        objc_release(v47);
        objc_release(v19);
      }
      objc_release(v18);
    }
    if ( !(unsigned int)objc_msgSend(v6, "hasProperty:", CFSTR("binary-mode")) )
    {
LABEL_22:
      if ( !(unsigned int)objc_msgSend(v6, "hasProperty:", CFSTR("body")) )
        goto LABEL_31;
      v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "valueForProperty:", CFSTR("body")));
      if ( (unsigned int)objc_msgSend(v22, "isString") )
      {
        v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v22, "toString"));
        v24 = objc_retainAutoreleasedReturnValue(-[__CFString dataUsingEncoding:](v23, "dataUsingEncoding:", 4));
LABEL_27:
        v25 = v24;
        goto LABEL_28;
      }
      if ( (unsigned int)objc_msgSend(v22, "isArray") )
      {
        v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v22, "toArray"));
        v24 = objc_retainAutoreleasedReturnValue(
                +[NSJSONSerialization dataWithJSONObject:options:error:](
                  &OBJC_CLASS___NSJSONSerialization,
                  "dataWithJSONObject:options:error:",
                  v23,
                  0,
                  0));
        goto LABEL_27;
      }
      if ( (unsigned int)objc_msgSend(v22, "isDate") )
      {
        v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "toDate"));
        v34 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@"), v23));
        v35 = objc_retainAutoreleasedReturnValue(-[NSString dataUsingEncoding:](v34, "dataUsingEncoding:", 4));
LABEL_51:
        v25 = v35;
        objc_release(v34);
LABEL_28:
        objc_release(v23);
        if ( v25 )
          -[NSMutableURLRequest setHTTPBody:](v9, "setHTTPBody:", v25);
        goto LABEL_30;
      }
      if ( ((unsigned int)objc_msgSend(v22, "isNull") & 1) == 0 )
      {
        if ( (unsigned int)objc_msgSend(v22, "isNumber") )
        {
          v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "toNumber"));
          v34 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@"), v23));
          v35 = objc_retainAutoreleasedReturnValue(-[NSString dataUsingEncoding:](v34, "dataUsingEncoding:", 4));
          goto LABEL_51;
        }
        if ( (unsigned int)objc_msgSend(v22, "isObject") )
        {
          v41 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "context"));
          v42 = (unsigned int)objc_msgSend(v41, "typedArrayTypeWithObject:", v22);
          objc_release(v41);
          if ( v42 == 10 )
          {
            v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v22, "toDictionary"));
            v24 = objc_retainAutoreleasedReturnValue(
                    +[NSJSONSerialization dataWithJSONObject:options:error:](
                      &OBJC_CLASS___NSJSONSerialization,
                      "dataWithJSONObject:options:error:",
                      v23,
                      0,
                      0));
          }
          else
          {
            objc_msgSend(v4, "setBinaryBodyMode:", 1);
            v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "context"));
            v24 = objc_retainAutoreleasedReturnValue(-[__CFString dataWithTypedArray:](v23, "dataWithTypedArray:", v22));
          }
          goto LABEL_27;
        }
        if ( (unsigned int)objc_msgSend(v22, "isBoolean") )
        {
          if ( (unsigned int)objc_msgSend(v6, "toBool") )
            v43 = CFSTR("true");
          else
            v43 = CFSTR("false");
          v23 = objc_retain(v43);
          v24 = objc_retainAutoreleasedReturnValue(-[__CFString dataUsingEncoding:](v23, "dataUsingEncoding:", 4));
          goto LABEL_27;
        }
      }
      v25 = 0;
LABEL_30:
      objc_release(v22);
      objc_release(v25);
LABEL_31:
      if ( !(unsigned int)objc_msgSend(v6, "hasProperty:", CFSTR("timeout")) )
      {
        -[NSMutableURLRequest setTimeoutInterval:](v9, "setTimeoutInterval:", 5.0);
        goto LABEL_41;
      }
      v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "valueForProperty:", CFSTR("timeout")));
      if ( (unsigned int)objc_msgSend(v26, "isNumber") )
      {
        v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "toNumber"));
        v28 = (unsigned int)objc_msgSend(v27, "intValue");
      }
      else
      {
        v29 = 0.0;
        if ( !(unsigned int)objc_msgSend(v26, "isString") )
        {
LABEL_38:
          v30 = 5.0;
          if ( v29 != 0.0 )
            v30 = v29;
          -[NSMutableURLRequest setTimeoutInterval:](v9, "setTimeoutInterval:", v30);
          objc_release(v26);
LABEL_41:
          if ( (unsigned int)objc_msgSend(v6, "hasProperty:", CFSTR("proxy")) )
          {
            v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "valueForProperty:", CFSTR("proxy")));
            if ( (unsigned int)objc_msgSend(v31, "isBoolean") )
            {
              v10 = (__int64)objc_msgSend(v31, "toBool");
            }
            else if ( (unsigned int)objc_msgSend(v31, "isNumber") )
            {
              v32 = objc_retainAutoreleasedReturnValue(objc_msgSend(v31, "toNumber"));
              v10 = (int)objc_msgSend(v32, "intValue") > 0;
              objc_release(v32);
            }
            else
            {
              v10 = 1;
            }
            objc_release(v31);
          }
          else
          {
            v10 = 1;
          }
          if ( !(unsigned int)objc_msgSend(v6, "hasProperty:", CFSTR("policy")) )
            goto LABEL_61;
          v36 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "valueForProperty:", CFSTR("policy")));
          if ( (unsigned int)objc_msgSend(v36, "isNumber") )
          {
            v37 = objc_retainAutoreleasedReturnValue(objc_msgSend(v36, "toNumber"));
            v38 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@"), v37));
            v39 = (void *)v51[5];
            v51[5] = (__int64)v38;
            objc_release(v39);
          }
          else
          {
            if ( !(unsigned int)objc_msgSend(v36, "isString") )
            {
LABEL_60:
              objc_release(v36);
LABEL_61:
              objc_release(v15);
              goto LABEL_3;
            }
            v40 = objc_retainAutoreleasedReturnValue(objc_msgSend(v36, "toString"));
            v37 = (void *)v51[5];
            v51[5] = (__int64)v40;
          }
          objc_release(v37);
          goto LABEL_60;
        }
        v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "toString"));
        v28 = (unsigned int)objc_msgSend(v27, "intValue");
      }
      v29 = (double)v28;
      objc_release(v27);
      goto LABEL_38;
    }
    v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "valueForProperty:", CFSTR("binary-mode")));
    if ( (unsigned int)objc_msgSend(v20, "isBoolean") )
    {
      v21 = (unsigned __int64)objc_msgSend(v20, "toBool");
    }
    else
    {
      if ( !(unsigned int)objc_msgSend(v20, "isNumber") )
      {
        if ( (unsigned int)objc_msgSend(v20, "isString") )
        {
          v33 = objc_retainAutoreleasedReturnValue(objc_msgSend(v20, "toString"));
          objc_msgSend(v4, "setBinaryBodyMode:", objc_msgSend(v33, "isEqualToString:", CFSTR("true")));
          objc_release(v33);
        }
        goto LABEL_21;
      }
      v21 = (int)objc_msgSend(v20, "toInt32") > 0;
    }
    objc_msgSend(v4, "setBinaryBodyMode:", v21);
LABEL_21:
    objc_release(v20);
    goto LABEL_22;
  }
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "toString"));
  v8 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:](&OBJC_CLASS___NSURL, "URLWithString:", v7));
  v9 = objc_retainAutoreleasedReturnValue(+[NSMutableURLRequest requestWithURL:](&OBJC_CLASS___NSMutableURLRequest, "requestWithURL:", v8));
  objc_release(v8);
  objc_release(v7);
  -[NSMutableURLRequest setTimeoutInterval:](v9, "setTimeoutInterval:", 5.0);
  v10 = 1;
LABEL_3:
  v11 = objc_retainAutoreleasedReturnValue(+[DLWScriptContext sharedInstance](&OBJC_CLASS___DLWScriptContext, "sharedInstance"));
  v12 = objc_retainAutoreleasedReturnValue(
          -[DLWScriptContext signWithPolicy:skipScripting:](
            v11,
            "signWithPolicy:skipScripting:",
            v51[5],
            *((unsigned __int8 *)v57 + 24)));
  objc_release(v11);
  -[NSMutableURLRequest setValue:forHTTPHeaderField:](
    v9,
    "setValue:forHTTPHeaderField:",
    v12,
    CFSTR("Proxy-Authorization"));
  objc_release(v12);
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "method"));
  -[NSMutableURLRequest setHTTPMethod:](v9, "setHTTPMethod:", v13);
  objc_release(v13);
  v14 = objc_retainAutoreleasedReturnValue(+[DLWScriptContext sharedInstance](&OBJC_CLASS___DLWScriptContext, "sharedInstance"));
  v44[0] = _NSConcreteStackBlock;
  v44[1] = 3254779904LL;
  v44[2] = sub_100016620;
  v44[3] = &unk_100718C10;
  v45 = objc_retain(v4);
  -[DLWScriptContext request:proxy:completionHandler:](v14, "request:proxy:completionHandler:", v9, v10, v44);
  objc_release(v14);
  objc_release(v45);
  v15 = v9;
LABEL_4:
  objc_release(v15);
LABEL_16:
  objc_release(v6);
  _Block_object_dispose(&v50, 8);
  objc_release(v55);
  _Block_object_dispose(&v56, 8);
  objc_release(v4);
}
