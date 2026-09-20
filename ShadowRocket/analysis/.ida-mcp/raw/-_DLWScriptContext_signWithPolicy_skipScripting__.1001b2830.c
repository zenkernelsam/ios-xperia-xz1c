// -[DLWScriptContext signWithPolicy:skipScripting:] @ 0x1001b2830
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWScriptContext signWithPolicy:skipScripting:](DLWScriptContext *self, SEL a2, id a3, bool a4)
{
  _BOOL8 v4; // x19
  id v6; // x21
  DLWBearerToken *v7; // x20
  id v8; // x19

  v4 = a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptContext bearerToken](self, "bearerToken"));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWBearerToken signWithPolicy:skipScripting:](v7, "signWithPolicy:skipScripting:", v6, v4));
  objc_release(v6);
  objc_release(v7);
  return objc_autoreleaseReturnValue(v8);
}
