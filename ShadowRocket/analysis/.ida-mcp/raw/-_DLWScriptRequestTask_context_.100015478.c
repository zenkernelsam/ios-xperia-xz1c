// -[DLWScriptRequestTask context] @ 0x100015478
id __cdecl -[DLWScriptRequestTask context](DLWScriptRequestTask *self, SEL a2)
{
  JSManagedValue *v2; // x19
  JSValue *v3; // x20
  JSContext *v4; // x21

  v2 = objc_retainAutoreleasedReturnValue(-[DLWScriptRequestTask urlOrOptions](self, "urlOrOptions"));
  v3 = objc_retainAutoreleasedReturnValue(-[JSManagedValue value](v2, "value"));
  v4 = objc_retainAutoreleasedReturnValue(-[JSValue context](v3, "context"));
  objc_release(v3);
  objc_release(v2);
  return objc_autoreleaseReturnValue(v4);
}
