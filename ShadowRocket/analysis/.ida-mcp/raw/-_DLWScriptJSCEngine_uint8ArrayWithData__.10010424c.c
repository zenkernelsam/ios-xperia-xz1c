// -[DLWScriptJSCEngine uint8ArrayWithData:] @ 0x10010424c
id __cdecl -[DLWScriptJSCEngine uint8ArrayWithData:](DLWScriptJSCEngine *self, SEL a2, id a3)
{
  id v4; // x20
  JSContext *v5; // x19
  id v6; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptJSCEngine context](self, "context"));
  v6 = objc_retainAutoreleasedReturnValue(-[JSContext uint8ArrayWithData:](v5, "uint8ArrayWithData:", v4));
  objc_release(v4);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v6);
}
