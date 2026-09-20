// -[DLWScriptJSCEngine valueWithObject:] @ 0x100104100
id __cdecl -[DLWScriptJSCEngine valueWithObject:](DLWScriptJSCEngine *self, SEL a2, id a3)
{
  id v4; // x21
  JSContext *v5; // x19
  JSValue *v6; // x20

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptJSCEngine context](self, "context"));
  v6 = objc_retainAutoreleasedReturnValue(+[JSValue valueWithObject:inContext:](&OBJC_CLASS___JSValue, "valueWithObject:inContext:", v4, v5));
  objc_release(v4);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v6);
}
