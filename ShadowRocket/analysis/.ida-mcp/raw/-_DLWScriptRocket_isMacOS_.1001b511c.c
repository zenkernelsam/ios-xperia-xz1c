// -[DLWScriptRocket isMacOS] @ 0x1001b511c
bool __cdecl -[DLWScriptRocket isMacOS](DLWScriptRocket *self, SEL a2)
{
  NSProcessInfo *v2; // x19
  unsigned __int8 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(+[NSProcessInfo processInfo](&OBJC_CLASS___NSProcessInfo, "processInfo"));
  v3 = -[NSProcessInfo isMacCatalystApp](v2, "isMacCatalystApp");
  objc_release(v2);
  return v3;
}
