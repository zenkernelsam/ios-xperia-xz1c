// -[DLWScriptJSCEngine undefinedValue] @ 0x1001040ac
id __cdecl -[DLWScriptJSCEngine undefinedValue](DLWScriptJSCEngine *self, SEL a2)
{
  JSContext *v2; // x20
  JSValue *v3; // x19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWScriptJSCEngine context](self, "context"));
  v3 = objc_retainAutoreleasedReturnValue(+[JSValue valueWithUndefinedInContext:](&OBJC_CLASS___JSValue, "valueWithUndefinedInContext:", v2));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
