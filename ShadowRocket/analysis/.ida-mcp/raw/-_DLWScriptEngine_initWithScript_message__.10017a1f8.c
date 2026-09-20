// -[DLWScriptEngine initWithScript:message:] @ 0x10017a1f8
DLWScriptEngine *__cdecl -[DLWScriptEngine initWithScript:message:](DLWScriptEngine *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  DLWScriptEngine *v8; // x0
  DLWScriptEngine *v9; // x21
  void *v10; // x22
  void *v11; // x22
  void *v12; // x23
  objc_super v14; // [xsp+0h] [xbp-40h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v14.receiver = self;
  v14.super_class = (Class)&OBJC_CLASS___DLWScriptEngine;
  v8 = -[DLWScriptEngine init](&v14, "init");
  v9 = v8;
  if ( v8 )
  {
    -[DLWScriptEngine setScript:](v8, "setScript:", v6);
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "uuid"));
    -[DLWScriptEngine setUuid:](v9, "setUuid:", v10);
    objc_release(v10);
    -[DLWScriptEngine setMessage:](v9, "setMessage:", v7);
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "scriptPath"));
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "lastPathComponent"));
    -[DLWScriptEngine setName:](v9, "setName:", v12);
    objc_release(v12);
    objc_release(v11);
  }
  objc_release(v7);
  objc_release(v6);
  return v9;
}
