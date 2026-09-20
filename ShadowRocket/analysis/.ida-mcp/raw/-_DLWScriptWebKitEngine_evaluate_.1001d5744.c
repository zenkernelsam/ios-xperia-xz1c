// -[DLWScriptWebKitEngine evaluate] @ 0x1001d5744
bool __cdecl -[DLWScriptWebKitEngine evaluate](DLWScriptWebKitEngine *self, SEL a2)
{
  DLWScriptItem *v3; // x19
  DLWScriptItem *v4; // x21
  NSString *v5; // x19
  void *v6; // x21
  NSMutableDictionary *v7; // x22
  id v8; // x21
  DLWScriptItem *v9; // x22
  NSString *v10; // x23
  DLWScriptMessage *v11; // x23
  bool v12; // w22
  NSString *v13; // x24
  id v14; // x20
  NSString *v15; // x24
  DLWLogger *v16; // x19
  NSString *v17; // x21
  DLWScriptMessage *v18; // x19
  DLWLogger *v19; // x21
  NSString *v20; // x22
  DLWScriptMessage *v21; // x20
  _QWORD v23[4]; // [xsp+8h] [xbp-A8h] BYREF
  id v24; // [xsp+28h] [xbp-88h]
  id v25; // [xsp+30h] [xbp-80h]
  _QWORD v26[4]; // [xsp+38h] [xbp-78h] BYREF
  id v27; // [xsp+58h] [xbp-58h]

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine script](self, "script"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine script](self, "script"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem code](v4, "code"));
    objc_release(v4);
    if ( v5 )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[NSMutableString string](&OBJC_CLASS___NSMutableString, "string"));
      objc_msgSend(v6, "appendString:", CFSTR("(function($jsb){ try {\n"));
      objc_msgSend(v6, "appendString:", CFSTR("const $jsBindings = {};\n"));
      v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptWebKitEngine injectedValues](self, "injectedValues"));
      v26[0] = _NSConcreteStackBlock;
      v26[1] = 3254779904LL;
      v26[2] = sub_1001D5AE8;
      v26[3] = &unk_10071AE40;
      v8 = objc_retain(v6);
      v27 = v8;
      -[NSMutableDictionary enumerateKeysAndObjectsUsingBlock:](v7, "enumerateKeysAndObjectsUsingBlock:", v26);
      objc_release(v7);
      v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine script](self, "script"));
      v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem jsvar](v9, "jsvar"));
      objc_msgSend(v8, "appendFormat:", CFSTR("$jsb.$object = $%@;\n"), v10);
      objc_release(v10);
      objc_release(v9);
      objc_msgSend(
        v8,
        "appendString:",
        CFSTR("const { $persistentStore, $httpAPI, $httpClient, $done, console, jsbPostMessage, jsbPrompt, globalThis } = $jsbRuntime($jsb, $script, $jsBindings);\n"));
      objc_msgSend(v8, "appendString:", v5);
      objc_msgSend(
        v8,
        "appendString:",
        CFSTR(";\n return true; } catch (e) { return String(e); } })({$persistentStore, $httpAPI, $httpClient, $done, console});"));
      v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine message](self, "message"));
      v12 = v11 != 0;
      if ( v11 )
      {
        v13 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine uuid](self, "uuid"));
        -[DLWScriptWebKitEngine setInjectedValues:](self, "setInjectedValues:", 0);
        v14 = objc_retainAutoreleasedReturnValue(+[DLWWebKitRuntimePool sharedPool](&OBJC_CLASS___DLWWebKitRuntimePool, "sharedPool"));
        v23[0] = _NSConcreteStackBlock;
        v23[1] = 3254779904LL;
        v23[2] = sub_1001D5CA8;
        v23[3] = &unk_10071DEA0;
        v24 = v13;
        v25 = objc_retain(v11);
        v15 = objc_retain(v13);
        objc_msgSend(v14, "evaluateJavaScript:message:completionHandler:", v8, v25, v23);
        objc_release(v14);
        objc_release(v25);
        objc_release(v24);
        objc_release(v15);
      }
      objc_release(v11);
      objc_release(v27);
      objc_release(v8);
    }
    else
    {
      if ( byte_100804E10 == 1 )
      {
        v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v20 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine uuid](self, "uuid"));
        -[DLWLogger log:format:](
          v19,
          "log:format:",
          3,
          CFSTR("script webkit <%@> evaluate error => no script code"),
          v20);
        objc_release(v20);
        objc_release(v19);
      }
      v21 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine message](self, "message"));
      -[DLWScriptMessage except](v21, "except");
      objc_release(v21);
      v12 = 0;
    }
    objc_release(v5);
  }
  else
  {
    if ( byte_100804E10 == 1 )
    {
      v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v17 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine uuid](self, "uuid"));
      -[DLWLogger log:format:](v16, "log:format:", 3, CFSTR("script webkit <%@> evaluate error => no script"), v17);
      objc_release(v17);
      objc_release(v16);
    }
    v18 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine message](self, "message"));
    -[DLWScriptMessage except](v18, "except");
    objc_release(v18);
    return 0;
  }
  return v12;
}
