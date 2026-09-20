// -[JSContext invalidate] @ 0x10010348c
void __cdecl -[JSContext invalidate](JSContext *self, SEL a2)
{
  JSValue *v3; // x19
  id v4; // x0
  void *v5; // x21

  v3 = objc_retainAutoreleasedReturnValue(-[JSContext objectForKeyedSubscript:](self, "objectForKeyedSubscript:", CFSTR("$native")));
  v4 = objc_retainAutoreleasedReturnValue(-[JSValue toObjectOfClass:](v3, "toObjectOfClass:", objc_opt_class(&OBJC_CLASS___DLWScriptJSCBridge)));
  v5 = v4;
  if ( v4 )
    objc_msgSend(v4, "invalidate");
  -[JSContext setExceptionHandler:](self, "setExceptionHandler:", 0);
  objc_release(v5);
  objc_release(v3);
}
