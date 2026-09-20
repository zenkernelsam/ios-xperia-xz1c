// -[DLWScriptJSCEngine typedArrayTypeWithObject:] @ 0x10010417c
int __cdecl -[DLWScriptJSCEngine typedArrayTypeWithObject:](DLWScriptJSCEngine *self, SEL a2, id a3)
{
  id v4; // x20
  JSContext *v5; // x19
  int v6; // w21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptJSCEngine context](self, "context"));
  v6 = -[JSContext typedArrayTypeWithObject:](v5, "typedArrayTypeWithObject:", v4);
  objc_release(v4);
  objc_release(v5);
  return v6;
}
