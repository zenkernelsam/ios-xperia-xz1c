// -[DLWWebKitRuntimePool handleDone:messageId:] @ 0x100129710
void __cdecl -[DLWWebKitRuntimePool handleDone:messageId:](DLWWebKitRuntimePool *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x21
  NSMutableDictionary *v8; // x22
  void *v9; // x20
  void *v10; // x21
  __int64 v11; // x0
  __int64 v12; // x0
  id v13; // x22
  void *v14; // x23
  __int64 v15; // x0
  char isKindOfClass; // w24
  void *v17; // x23
  __int64 v18; // x0
  void *v19; // x23
  void *v20; // x24
  __int64 v21; // x0
  __int64 v22; // x24
  void *v23; // x24

  v6 = objc_retain(a3);
  if ( a4 )
  {
    v7 = objc_retain(a4);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntimePool map](self, "map"));
    v9 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v8, "objectForKeyedSubscript:", v7));
    objc_release(v7);
    objc_release(v8);
    if ( !v9 )
    {
LABEL_19:
      objc_release(v9);
      goto LABEL_20;
    }
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "message"));
    if ( ((unsigned int)objc_msgSend(v10, "finished") & 1) == 0 )
    {
      v11 = objc_opt_class(&OBJC_CLASS___NSDictionary);
      if ( (objc_opt_isKindOfClass(v6, v11) & 1) != 0 )
      {
        v12 = objc_opt_class(&OBJC_CLASS___DLWHTTPRequestMessage);
        if ( (objc_opt_isKindOfClass(v10, v12) & 1) != 0 )
        {
          v13 = objc_retain(v10);
          v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("response")));
          v15 = objc_opt_class(&OBJC_CLASS___NSDictionary);
          isKindOfClass = objc_opt_isKindOfClass(v14, v15);
          objc_release(v14);
          if ( (isKindOfClass & 1) != 0 )
          {
            v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("response")));
            objc_msgSend(v13, "setResponse:", v17);
            goto LABEL_15;
          }
        }
        else
        {
          v18 = objc_opt_class(&OBJC_CLASS___DLWHTTPResponseMessage);
          if ( (objc_opt_isKindOfClass(v10, v18) & 1) == 0 )
          {
LABEL_17:
            objc_msgSend(v10, "finish");
            goto LABEL_18;
          }
          v13 = objc_retain(v10);
        }
        v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("headers")));
        objc_msgSend(v13, "setHeaders:", v19);
        objc_release(v19);
        v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("body-base64")));
        objc_release(v20);
        v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("body")));
        if ( v20 )
        {
          objc_msgSend(v13, "setBody64:", v17);
        }
        else
        {
          v21 = objc_opt_class(&OBJC_CLASS___NSString);
          v22 = (unsigned __int8)objc_opt_isKindOfClass(v17, v21);
          objc_release(v17);
          if ( (v22 & 1) == 0 )
          {
LABEL_16:
            objc_release(v10);
            goto LABEL_17;
          }
          v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("body")));
          v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "dataUsingEncoding:", 4));
          objc_msgSend(v13, "setData:", v23);
          objc_release(v23);
        }
LABEL_15:
        objc_release(v17);
        goto LABEL_16;
      }
      objc_msgSend(v10, "except");
    }
LABEL_18:
    objc_release(v10);
    goto LABEL_19;
  }
LABEL_20:
  objc_release(v6);
}
