// -[DLWScriptRocket isiOS] @ 0x1001b50d0
bool __cdecl -[DLWScriptRocket isiOS](DLWScriptRocket *self, SEL a2)
{
  NSProcessInfo *v2; // x19
  unsigned __int8 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(+[NSProcessInfo processInfo](&OBJC_CLASS___NSProcessInfo, "processInfo"));
  v3 = -[NSProcessInfo isMacCatalystApp](v2, "isMacCatalystApp");
  objc_release(v2);
  return v3 ^ 1;
}
