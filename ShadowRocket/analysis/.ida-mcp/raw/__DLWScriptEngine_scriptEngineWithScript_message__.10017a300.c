// +[DLWScriptEngine scriptEngineWithScript:message:] @ 0x10017a300
id __cdecl +[DLWScriptEngine scriptEngineWithScript:message:](id a1, SEL a2, id a3, id a4)
{
  id v5; // x19
  id v6; // x20
  void *v7; // x21
  unsigned int v8; // w22
  void *v9; // x21
  unsigned int v10; // w0
  unsigned int v11; // w22
  __objc2_class **v12; // x8
  void *v13; // x21

  v5 = objc_retain(a3);
  v6 = objc_retain(a4);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "engine"));
  v8 = (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("auto"));
  objc_release(v7);
  if ( v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "type"));
    v10 = (unsigned int)objc_msgSend(v9, "hasPrefix:", CFSTR("http-"));
  }
  else
  {
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "engine"));
    v10 = (unsigned int)objc_msgSend(v9, "isEqualToString:", CFSTR("webview"));
  }
  v11 = v10;
  objc_release(v9);
  v12 = &classRef_DLWScriptWebKitEngine;
  if ( !v11 )
    v12 = &classRef_DLWScriptJSCEngine;
  v13 = objc_msgSend(objc_alloc(*v12), "initWithScript:message:", v5, v6);
  objc_release(v6);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v13);
}
