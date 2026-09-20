// -[DLWScriptJSCEngine objectForKeyedSubscript:] @ 0x100103fcc
id __cdecl -[DLWScriptJSCEngine objectForKeyedSubscript:](DLWScriptJSCEngine *self, SEL a2, id a3)
{
  id v4; // x20
  JSContext *v5; // x19
  JSValue *v6; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptJSCEngine context](self, "context"));
  v6 = objc_retainAutoreleasedReturnValue(-[JSContext objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v4));
  objc_release(v4);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v6);
}
