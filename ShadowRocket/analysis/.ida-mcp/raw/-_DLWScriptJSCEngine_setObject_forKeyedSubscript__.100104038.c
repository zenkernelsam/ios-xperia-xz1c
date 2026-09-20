// -[DLWScriptJSCEngine setObject:forKeyedSubscript:] @ 0x100104038
void __cdecl -[DLWScriptJSCEngine setObject:forKeyedSubscript:](DLWScriptJSCEngine *self, SEL a2, id a3, id a4)
{
  id v6; // x21
  id v7; // x19
  JSContext *v8; // x20

  v6 = objc_retain(a4);
  v7 = objc_retain(a3);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptJSCEngine context](self, "context"));
  -[JSContext setObject:forKeyedSubscript:](v8, "setObject:forKeyedSubscript:", v7, v6);
  objc_release(v6);
  objc_release(v7);
  objc_release(v8);
}
