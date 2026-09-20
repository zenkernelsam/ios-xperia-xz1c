// -[DLWScriptJSCEngine dataWithTypedArray:] @ 0x1001041e0
id __cdecl -[DLWScriptJSCEngine dataWithTypedArray:](DLWScriptJSCEngine *self, SEL a2, id a3)
{
  id v4; // x20
  JSContext *v5; // x19
  id v6; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptJSCEngine context](self, "context"));
  v6 = objc_retainAutoreleasedReturnValue(-[JSContext dataWithTypedArray:](v5, "dataWithTypedArray:", v4));
  objc_release(v4);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v6);
}
